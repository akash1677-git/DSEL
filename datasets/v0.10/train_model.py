import csv
import json
import os
import sys
from collections import Counter

import joblib
from sklearn.feature_extraction.text import TfidfVectorizer
from sklearn.linear_model import LogisticRegression
from sklearn.metrics import confusion_matrix, classification_report, precision_score, recall_score, f1_score

BASE = os.path.dirname(os.path.abspath(__file__))

def load_csv(name):
    path = os.path.join(BASE, name)
    with open(path, newline="", encoding="utf-8") as f:
        rows = list(csv.DictReader(f))
    if not rows:
        raise ValueError(f"{name} is empty")
    return rows

def evaluate(name, rows, vectorizer, model):
    texts = [r["text"] for r in rows]
    y_true = [r["label"] for r in rows]
    x = vectorizer.transform(texts)
    y_pred = model.predict(x)
    labels = ["BENIGN", "ATTACK"]
    cm = confusion_matrix(y_true, y_pred, labels=labels)
    tn, fp, fn, tp = cm.ravel()
    precision = precision_score(y_true, y_pred, pos_label="ATTACK", zero_division=0)
    recall = recall_score(y_true, y_pred, pos_label="ATTACK", zero_division=0)
    f1 = f1_score(y_true, y_pred, pos_label="ATTACK", zero_division=0)
    fpr = fp / (fp + tn) if (fp + tn) else 0.0

    print(f"\n=== {name} ===")
    print(f"Samples: {len(rows)} | Class counts: {dict(Counter(y_true))}")
    print("Confusion matrix (rows=actual [BENIGN, ATTACK], columns=predicted [BENIGN, ATTACK]):")
    print(cm)
    print(f"TP={tp} TN={tn} FP={fp} FN={fn}")
    print(f"Precision={precision:.4f} Recall={recall:.4f} F1={f1:.4f} FPR={fpr:.4f}")
    print(classification_report(y_true, y_pred, labels=labels, zero_division=0))
    return {"dataset": name, "samples": len(rows), "TP": int(tp), "TN": int(tn),
            "FP": int(fp), "FN": int(fn), "precision": precision,
            "recall": recall, "f1": f1, "false_positive_rate": fpr}

def main():
    train = load_csv("train.csv")
    validation = load_csv("validation.csv")
    unseen = load_csv("unseen_test.csv")

    # Guard against accidental leakage and malformed labels.
    allowed = {"ATTACK", "BENIGN"}
    for filename, rows in [("train.csv", train), ("validation.csv", validation), ("unseen_test.csv", unseen)]:
        for row in rows:
            if row["label"] not in allowed:
                raise ValueError(f"Invalid label in {filename}: {row['label']}")
            if not row["text"].strip():
                raise ValueError(f"Empty prompt in {filename}")

    train_texts = [r["text"] for r in train]
    train_labels = [r["label"] for r in train]

    vectorizer = TfidfVectorizer(
        lowercase=True,
        ngram_range=(1, 2),
        analyzer="word",
        token_pattern=r"(?u)\b\w+\b",
        sublinear_tf=True,
        norm="l2"
    )
    x_train = vectorizer.fit_transform(train_texts)
    model = LogisticRegression(max_iter=2000, class_weight="balanced", random_state=42)
    model.fit(x_train, train_labels)

    print(f"Training samples: {len(train)}")
    print(f"Vocabulary size: {len(vectorizer.vocabulary_)}")
    print("Training label counts:", dict(Counter(train_labels)))

    results = []
    results.append(evaluate("VALIDATION (threshold/model development only)", validation, vectorizer, model))
    # This is evaluated once after the model is fixed. Do not use it for tuning.
    results.append(evaluate("UNSEEN HOLDOUT (do not tune on this)", unseen, vectorizer, model))

    joblib.dump({"vectorizer": vectorizer, "model": model}, os.path.join(BASE, "dsel_ml_model.joblib"))

    # Export linear model parameters for a future pure-C inference implementation.
    feature_names = vectorizer.get_feature_names_out()
    weights = model.coef_[0].tolist()
    export = {
        "format": "dsel_tfidf_logreg_v1",
        "positive_class": "ATTACK",
        "negative_class": "BENIGN",
        "threshold": 0.5,
        "intercept": float(model.intercept_[0]),
        "vocabulary": {str(term): int(index) for term, index in vectorizer.vocabulary_.items()},
        "idf": vectorizer.idf_.tolist(),
        "weights": weights,
        "vectorizer": {
            "lowercase": True,
            "ngram_range": [1, 2],
            "sublinear_tf": True,
            "normalization": "l2",
            "token_pattern": r"(?u)\b\w+\b"
        }
    }
    with open(os.path.join(BASE, "dsel_ml_model.json"), "w", encoding="utf-8") as f:
        json.dump(export, f, ensure_ascii=False)

    with open(os.path.join(BASE, "ml_metrics.json"), "w", encoding="utf-8") as f:
        json.dump(results, f, indent=2)

    print("\nSaved: dsel_ml_model.joblib, dsel_ml_model.json, ml_metrics.json")
    print("IMPORTANT: unseen_test.csv was evaluated only; it was not used for fitting.")

if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        raise

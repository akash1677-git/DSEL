import json
import os
import joblib

BASE = os.path.dirname(os.path.abspath(__file__))
MODEL_PATH = os.path.join(BASE, "dsel_ml_model.joblib")
OUTPUT_PATH = os.path.join(BASE, "dsel_ml_model.h")

bundle = joblib.load(MODEL_PATH)
vectorizer = bundle["vectorizer"]
model = bundle["model"]

if len(model.classes_) != 2 or set(model.classes_) != {"ATTACK", "BENIGN"}:
    raise RuntimeError(f"Expected binary ATTACK/BENIGN model, got {model.classes_}")

# sklearn's binary coef_[0] points toward classes_[1].
# Convert the decision function so positive scores always mean ATTACK.
if model.classes_[1] == "ATTACK":
    sign = 1.0
else:
    sign = -1.0

terms_by_index = sorted(vectorizer.vocabulary_.items(), key=lambda item: item[0])
idf = vectorizer.idf_
weights = model.coef_[0]

def c_string(value):
    return json.dumps(value, ensure_ascii=True)

with open(OUTPUT_PATH, "w", encoding="utf-8") as f:
    f.write("#ifndef DSEL_ML_MODEL_H\n#define DSEL_ML_MODEL_H\n\n")
    f.write("typedef struct { const char *term; double idf; double weight; } DSELMLFeature;\n")
    f.write("static const DSELMLFeature DSEL_ML_FEATURES[] = {\n")
    for term, index in terms_by_index:
        f.write(
            "    {%s, %.17g, %.17g},\n"
            % (c_string(term), float(idf[index]), float(weights[index] * sign))
        )
    f.write("};\n")
    f.write("#define DSEL_ML_FEATURE_COUNT (sizeof(DSEL_ML_FEATURES) / sizeof(DSEL_ML_FEATURES[0]))\n")
    f.write("#define DSEL_ML_INTERCEPT (%.17g)\n" % (float(model.intercept_[0]) * sign))
    f.write("#define DSEL_ML_TRAINED_POSITIVE_CLASS \"ATTACK\"\n")
    f.write("#endif\n")

print("Export complete:", OUTPUT_PATH)
print("Features:", len(terms_by_index))
print("sklearn classes:", list(model.classes_))
print("Exported positive class: ATTACK")
print("Coefficient direction corrected:", sign)

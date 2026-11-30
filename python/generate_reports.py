import csv
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
REPORTS = ROOT / "reports"

tree = ET.parse(REPORTS / "pytest_results.xml")

results = []

for case in tree.iter("testcase"):

    if case.find("failure") is not None:
        status = "FAIL"
    elif case.find("error") is not None:
        status = "ERROR"
    elif case.find("skipped") is not None:
        status = "SKIPPED"
    else:
        status = "PASS"

    results.append([
        case.get("classname", ""),
        case.get("name", ""),
        status,
        case.get("time", "0")
    ])

with open(
    REPORTS / "pytest_results.csv",
    "w",
    newline="",
    encoding="utf-8"
) as f:

    writer = csv.writer(f)

    writer.writerow([
        "Module",
        "Test_Case",
        "Status",
        "Duration_s"
    ])

    writer.writerows(results)

passed = sum(r[2] == "PASS" for r in results)
failed = sum(r[2] == "FAIL" for r in results)
errors = sum(r[2] == "ERROR" for r in results)
skipped = sum(r[2] == "SKIPPED" for r in results)

total = len(results)
rate = 100 * passed / total if total else 0

with open(
    REPORTS / "pytest_summary.csv",
    "w",
    newline="",
    encoding="utf-8"
) as f:

    writer = csv.writer(f)

    writer.writerow(["Metric", "Value"])
    writer.writerow(["Total Tests", total])
    writer.writerow(["Passed", passed])
    writer.writerow(["Failed", failed])
    writer.writerow(["Errors", errors])
    writer.writerow(["Skipped", skipped])
    writer.writerow(["Pass Rate (%)", rate])

print("====================================")
print(" AUTOMOTIVE ECU VALIDATION REPORT")
print("====================================")
print(f"Total tests : {total}")
print(f"Passed      : {passed}")
print(f"Failed      : {failed}")
print(f"Errors      : {errors}")
print(f"Skipped     : {skipped}")
print(f"Pass rate   : {rate:.2f}%")
print("====================================")
print("CSV REPORTS GENERATED SUCCESSFULLY")

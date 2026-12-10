import csv
import hashlib
from pathlib import Path

# dataset = Path(__file__).parent / "tmdb_dataset" / "movies_10k.csv"
# output = Path(__file__).parent / "tmdb_dataset" / "movies_10k_hashed.csv"
dataset = Path(__file__).parent / "tmdb_dataset" / "movies_70k.csv"
output = Path(__file__).parent / "tmdb_dataset" / "movies_70k_hashed.csv"

columns = [
    "id",
    "title",
    "release_date",
    "popularity",
    "vote_average",
    "vote_count",
    "genres",
]

def md5_for_row(row):
    values = "".join("" if row.get(col) is None else str(row[col]) for col in columns)
    return hashlib.md5(values.encode("utf-8")).hexdigest()

def main():
    with dataset.open("r", newline="", encoding="utf-8") as source:
        reader = csv.DictReader(source)
        if reader.fieldnames is None:
            raise ValueError(f"Dataset has no header: {dataset}")

        colnames = list(reader.fieldnames)
        if "md5" not in colnames:
            colnames.append("md5")

        with output.open("w", newline="", encoding="utf-8") as destination:
            writer = csv.DictWriter(destination, fieldnames=colnames)
            writer.writeheader()

            for row in reader:
                row["md5"] = md5_for_row(row)
                writer.writerow(row)

if __name__ == "__main__":
    main()


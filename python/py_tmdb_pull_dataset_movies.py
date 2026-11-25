import time

import requests
import os
import csv
import pandas as pd
from pathlib import Path

#fyi, the file is .gitignore'd, sorry, you can't have these.
# please refer yourself to https://developer.themoviedb.org/docs/getting-started to get your own API keys.
from py_fetch_apikeys import api_read_access_token, api_key




MOVIES_DIR = Path.cwd() / "tmdb_dataset"
os.mkdir(MOVIES_DIR) if not os.path.exists(MOVIES_DIR) else None

# NOT movies.csv, so the original 9,428 movie dataset (the one the report talks about) isn't overwritten.
# Copy this into cpp/tmdb_dataset/ and rename it when you're happy with it.
OUTPUT_FILE = MOVIES_DIR / "movies_large.csv"

# EACH PAGE DERIVES OF 20 MOVIES, and TMDB refuses any page past 500 (so 10,000 movies per query).
# To get MORE than 10,000 we ask for one release year at a time: every year gets its own 500 pages.
MAX_PAGES_PER_QUERY = 500
START_YEAR = 1990
END_YEAR = 2026
MIN_VOTE_COUNT = 10     # skips movies that almost nobody has rated, so vote_average actually means something
REQUEST_DELAY = 0.1     # seconds between requests (about 10 a second; TMDB's old limit was disabled in 2019)
SHUFFLE_OUTPUT = True   # the API hands them back year by year, most popular first, which is nearly sorted




# Convert IDS into genre names (will probably make this more streamlined; 17/10/26 nevermind, it works)
genres = {12: "Adventure", 14: "Fantasy", 16: "Animation", 18: "Drama", 27: "Horror", 28: "Action", 35: "Comedy", 36: "History", 37: "Western", 53: "Thriller", 80: "Crime", 99: "Documentary", 878: "Science Fiction", 9648: "Mystery", 10402: "Music", 10770: "TV Movie", 10751: "Family", 10752: "War", 10749: "Romance"}
def genre_solver(genre_id):
    val = None
    try:
        val = genres[genre_id]
    except KeyError:
        val = "*" # Fixed crash, I forgot you can add encoding to the with open() statement.
    return val


# The token goes in a header instead of the URL, so it can't leak through logs or the printed address.
# (TMDB has no "read_token" parameter, so the old params were being ignored.)
HEADERS = {"Authorization": f"Bearer {api_read_access_token}", "accept": "application/json"}


# Fetch one page of movies from TMDB's discover endpoint. Returns the JSON, or None if it keeps failing.
def request_response(params):
    for attempt in range(5):
        time.sleep(REQUEST_DELAY) # helps avoid rate limiting

        try:
            response = requests.get("https://api.themoviedb.org/3/discover/movie",
                headers=HEADERS, params=params, timeout=30
            )
        except requests.exceptions.RequestException as error:
            print("⚠️⚠️Network problem: ", error)
            time.sleep(2 * (attempt + 1))
            continue

        code = response.status_code
        if code == 200:
            return response.json()

        if code == 429 or code >= 500: # too many requests / server hiccup: wait, then try the same page again
            try:
                wait = float(response.headers.get("Retry-After", 2 * (attempt + 1)))
            except ValueError:
                wait = 2 * (attempt + 1)
            print("⚠️⚠️Hit error code: ", str(code), f"- waiting {wait}s")
            time.sleep(wait)
        else: # 401 (bad key), 404 etc. won't fix themselves
            print("⚠️⚠️Hit error code: ", str(code), "- giving up on this page")
            return None

    return None




# Iterate and write the results to the movies csv file
with open(OUTPUT_FILE, "w", newline="", encoding="utf-8") as file:
    write = csv.DictWriter(file,
                           fieldnames=["id", "title", "release_date", "popularity", "vote_average", "vote_count", "genres"],
                           extrasaction="ignore") # set to ignore to dodge an error. Something to do with raising ValueError if a key is missing.
    write.writeheader()


    imovie = 0
    for year in range(START_YEAR, END_YEAR + 1):
        ipage = 1
        total_pages = 1 # corrected by the first response

        # A while loop, not a for loop: the old "ipage -= 1; continue" didn't retry anything in a for loop,
        # because a for loop resets ipage on the next pass. Here, ipage only moves on when a page succeeds.
        while ipage <= total_pages and ipage <= MAX_PAGES_PER_QUERY:
            json = request_response({
                "sort_by": "popularity.desc",
                "include_adult": "false",
                "vote_count.gte": MIN_VOTE_COUNT,
                "primary_release_date.gte": f"{year}-01-01",
                "primary_release_date.lte": f"{year}-12-31",
                "page": ipage,
            })

            if json is None:
                print(f"Giving up on {year}, page {ipage}")
                break

            total_pages = json["total_pages"]
            results = json["results"]

            for _, movie in enumerate(results, start=1):
                imovie += 1
                movie["genres"] = ", ".join(genre_solver(g) for g in movie["genre_ids"])
                movie["title"] = movie["title"].replace("\n", " ").replace("\r", " ") # a line break in a title would split the row in two
                write.writerow(movie)

            ipage += 1

        print(f"{year}: {total_pages} pages available, running total {imovie} movies")
        if total_pages > MAX_PAGES_PER_QUERY:
            print(f"   ⚠️ {year} has more than {MAX_PAGES_PER_QUERY * 20} matches, only the most popular were kept. Raise MIN_VOTE_COUNT, or split the year into months.")



# There's a duplication bug stemming from the website itself. This is a quick solution.
# (Most likely cause: popularity changes while we're fetching, so a movie can slide onto a page we've already read or skip past us.)
# keep_default_na=False stops pandas turning a movie actually called "None" or "NA" into an empty cell.
df = pd.read_csv(OUTPUT_FILE, keep_default_na=False)
df = df.drop_duplicates(subset="id", keep="last")
if SHUFFLE_OUTPUT:
    df = df.sample(frac=1, random_state=42) # the same shuffle every run, so the experiments can be repeated
df.to_csv(OUTPUT_FILE, index=False, encoding="utf-8")
print(f"Done: {len(df)} unique movies saved to {OUTPUT_FILE}")



import time

import requests
import os
import csv
import pandas as pd
from pathlib import Path
from py_fetch_apikeys import api_read_access_token, api_key #fyi, the file is .gitignore'd, sorry, you can't have these.


# print("API Read Access Token:", api_read_access_token)
# print("API Key:", api_key)

MOVIES_DIR = Path.cwd() / "tmdb_dataset"
os.mkdir(MOVIES_DIR) if not os.path.exists(MOVIES_DIR) else None

# EACH PAGE DERIVES OF 20 MOVIES. So: 20 * REQUREST_PAGES = MOVIES.
REQUEST_PAGES = 500 # 500 (10,000) is maxiumum for "popular"




# Convert IDS into genre names (will probably make this more streamlined; 17/10/26 nevermind, it works)
genres = {12: "Adventure", 14: "Fantasy", 16: "Animation", 18: "Drama", 27: "Horror", 28: "Action", 35: "Comedy", 36: "History", 37: "Western", 53: "Thriller", 80: "Crime", 99: "Documentary", 878: "Science Fiction", 9648: "Mystery", 10402: "Music", 10770: "TV Movie", 10751: "Family", 10752: "War", 10749: "Romance"}
def genre_solver(genre_id):
    val = None
    try:
        val = genres[genre_id]
    except KeyError:
        val = "*" # Fixed crash, I forgot you can add encoding to the with open() statement.
    return val


# Fetch the popular movies section from TMDB
def request_response(page=1):
    response = requests.get("https://api.themoviedb.org/3/movie/popular",
        params={"api_key": api_key, "read_token": api_read_access_token, "page": page}
    )
    return response





# Iterate and write the results to the movies csv file
with open(MOVIES_DIR / "movies.csv", "w", newline="", encoding="utf-8") as file:
    write = csv.DictWriter(file,
                           fieldnames=["id", "title", "release_date", "popularity", "vote_average", "vote_count", "genres"],
                           extrasaction="ignore") # set to ignore to dodge an error. Something to do with raising ValueError if a key is missing.
    write.writeheader()


    imovie = 0
    for ipage in range(1,REQUEST_PAGES+1):
        time.sleep(1) # helps avoid rate limiting
        response = request_response(ipage)
        code = response.status_code

        if code != 200: # aids to try again. Banking on the fact it doesn't get stuck forever.
            ipage -= 1
            continue

        json = response.json()
        results = json["results"]

        for _, movie in enumerate(results, start=1):
            imovie += 1
            movie["genres"] = ", ".join(genre_solver(g) for g in movie["genre_ids"])
            write.writerow(movie)
            print(f"{imovie}. {movie['title']}")



# There's a duplication bug stemming from the website itself. This is a quick solution.
df = pd.read_csv("tmdb_dataset/movies.csv")
df = df.drop_duplicates(subset="id", keep="last")
df.to_csv("tmdb_dataset/movies.csv", index=False, encoding="utf-8")


# Fixed
# with open(MOVIES_DIR / "movies.csv", "r") as file:
#     lines = file.readlines()

#     with open(MOVIES_DIR / "movies.csv", "w") as file:
#         file.writelines(line for line in lines if line.strip())

pass
import requests
import os
import csv
from pathlib import Path
from py_fetch_apikeys import api_read_access_token, api_key


# print("API Read Access Token:", api_read_access_token)
# print("API Key:", api_key)

MOVIES_DIR = Path.cwd() / "tmdb_dataset"
os.mkdir(MOVIES_DIR) if not os.path.exists(MOVIES_DIR) else None




# Convert IDS into genre names (will probably make this more streamlined)
genres = {878: "Science Fiction", 28: "Action", 12: "Adventure"}
def genre_solver(genre_id):
    val = None
    try:
        val = genres[genre_id]
    except KeyError:
        val = "FIXME"
    return val


# Fetch the popular movies section from TMDB
response = requests.get("https://api.themoviedb.org/3/movie/popular",
    params={"api_key": api_key, "read_token": api_read_access_token}
)
code = response.status_code
json = response.json()
results = json["results"]



# Iterate and write the results to the movies csv file
with open(MOVIES_DIR / "movies.csv", "w") as file:
    write = csv.DictWriter(file,
                           fieldnames=["id", "title", "release_date", "popularity", "vote_average", "vote_count", "genre_ids"],
                           extrasaction="ignore") # set to ignore to dodge an error. Something to do with raising ValueError if a key is missing.
    write.writeheader()

    for i, movie in enumerate(results, start=1):
        movie["genre_ids"] = ", ".join(genre_solver(g) for g in movie["genre_ids"])
        write.writerow(movie)
        print(f"{i}. {movie['title']}")
            
pass
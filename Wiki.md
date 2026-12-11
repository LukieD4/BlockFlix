# BlockFlix Wiki

BlockFlix is a desktop movie catalogue in C++17 and Qt 6. It searches, filters, sorts and edits up to 1,000,000 TMDB movie records.

> **How this wiki was written:** an AI assistant interviewed me about the development process, then drafted this page from my answers. I self-reviewed it before committing.

## Development machine

All timings in the report come from this machine, on a **Release** build (`-O2`):

| Part | Detail |
|---|---|
| CPU | AMD Ryzen 7 7800X3D (8 cores, 96 MB L3) |
| RAM | 64 GB (4 × 16 GB) DDR5-6000, Micron D-Die 1R |
| OS | Windows 11 Pro 10.0.26300 (Build 26300) |
| Compiler | GCC 13.1.0, x86_64-w64-mingw32 |
| Qt | 6.12.0 `mingw_64` |

CMake defaults to Debug (`-g`, `_GLIBCXX_ASSERTIONS`); the VS Code build cache is set to Release. Setup steps are in [README.md](README.md).

## Development process

The project started as a Python and Tkinter prototype. I moved to C++ because I wanted to try something new and stick with it, and Qt gave me confidence that I could build an interface in C++ and then a backend, such as CRUD. The hardest part was knowing when to use a reference and when to follow a pointer; mixing them up caused a lot of frustration.

I aimed to work on it bit by bit every day, but for personal reasons I often came back to it only every few weeks. I would usually make graphics (such as a Logo) to liven up my projects like these, but this time I focused entirely on the programming. GitHub issues helped me track a few things to do; looking back, I should have used them as my main to-do list.

## Data structure

Every movie lives in one `std::vector<Movie>`, owned by `main()` and passed by reference to the CRUD code:

```cpp
struct Movie {
    int id = 0;                // TMDB id
    std::string title;
    std::string release_date;  // YYYY-MM-DD (the ISO8601 format)
    float popularity = 0;
    float vote_average = 0;    // 0 to 10
    int vote_count = 0;
    std::string genres;        // "Action, Fantasy"
};
```

## How it works

| Operation | Code | Big O |
|---|---|---|
| Load | `load_scratch_movies_csv()` copies the CSV to `scratch_<name>.csv`, then parses it | O(n) |
| Search | `fill_list()` case-insensitive substring scan | O(n.m) |
| Sort | `bubble_sort_AZZA()` (no early exit) / `merge_sort_AZZA()` (stable) | O(n^2) / O(n log n) |
| Add | max-id scan, append one line | O(n) |
| Update / Delete | linear find, rewrite scratch file | O(n) |
| Verify | re-hash every row against its `md5` | O(n) |

Edits always go to the scratch copy, so the original dataset is never changed.

## Dataset

The data comes from the TMDB API (Python, `requests`). TMDB's trending and popular lists stop at about 10,000 movies, which gave the 10k file. For the 70k file, an AI-improved version of my script used a workaround from a source that I found online (Reddit or Stack Overflow): ask for one release year at a time, up to 2026. The 500k and 1M files were made in Sublime Text, which copes with files large enough to crash Notepad, by pasting the 70k rows repeatedly until each file reached its size. They are for scaling tests only.

Columns: `id, title, release_date, popularity, vote_average, vote_count, genres, md5`.

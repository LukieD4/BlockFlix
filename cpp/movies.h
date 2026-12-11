#pragma once
#include <fstream>
#include <string>
#include <vector>

const int CSV_TOTAL_COLUMNS = 7;

// true shows the debug widgets (csv / algo dropdowns, Verify, Sabotage). Shared by main.cpp and crud.cpp.
inline constexpr bool DEVELOPER_MODE = true;

// defines movie genres. Hardcoding it makes my life easier
const std::vector<std::string> GENRES = {
    "Adventure", "Fantasy", "Animation", "Drama", "Horror", "Action",
    "Comedy", "History", "Western", "Thriller", "Crime", "Documentary",
    "Science Fiction", "Mystery", "Music", "TV Movie", "Family", "War", "Romance"
};

struct Movie {
    int id = 0;
    std::string title;
    std::string release_date;
    float popularity = 0;
    float vote_average = 0;
    int vote_count = 0;
    std::string genres;
};

// Cuts one line of the CSV into pieces at each comma.
// Commas inside quotes dont count, e.g. "Science Fiction, Action" keeps as one piece.
inline std::vector<std::string> split_line(const std::string &line) {
    std::vector<std::string> pieces;
    std::string current;
    bool in_quotes = false;

    for (char c : line) {
        if (c == '"') {
            in_quotes = !in_quotes;           // entering or leaving quotes
        } else if (c == ',' && !in_quotes) {
            pieces.push_back(current);        // end of a piece
            current = "";
        } else {
            current += c;
        }
    }
    pieces.push_back(current);                // the last piece has no comma after it
    return pieces;
}

// Reads the whole CSV file and puts into a vector of Movies.
// If the file can't be opened, the vector is empty and *opened is set to false,
// so the caller can show an error.
inline std::vector<Movie> load_scratch_movies_csv(const std::string &path, bool *opened = nullptr) {
    std::vector<Movie> movies;
    std::ifstream original_file(path);

    if (opened) {
        *opened = original_file.is_open();
    }

    // clone original file
    std::ofstream write_scratch_file("scratch_" + path);
    write_scratch_file << original_file.rdbuf();
    original_file.close();
    write_scratch_file.close();

    // read from scratch file
    std::ifstream scratch_file("scratch_" + path);

    std::string line;

    std::getline(scratch_file, line);                 // skips the header lines (id, movie_title, etc)

    while (std::getline(scratch_file, line)) {

        std::vector<std::string> p = split_line(line);
        if (p.size() < CSV_TOTAL_COLUMNS) {
            continue;                         // not a full row, skip it
        }

        Movie m;
        m.id = std::stoi(p[0]);               // stoi / stof turn text into numbers
        m.title = p[1];
        m.release_date = p[2];
        m.popularity = std::stof(p[3]);
        m.vote_average = std::stof(p[4]);
        m.vote_count = std::stoi(p[5]);
        m.genres = p[6];

        movies.push_back(m);                  // add it to the end of the vector
    }
    return movies;
}

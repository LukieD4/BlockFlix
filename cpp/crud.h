#pragma once
#include "movies.h"
#include <functional>
#include <string>
#include <vector>

class QTableWidget;
class QWidget;
class QLineEdit;   // main.cpp's results table, only a pointer is needed here

// Each check returns "" when the value is fine, otherwise the message to show the user.
std::string validate_title(const std::string &title);
std::string validate_release_date(const std::string &date);   // YYYY-MM-DD, ISO8601
std::string validate_genre(const std::string &genre);         // must be one of GENRES
std::string validate_rating(const std::string &rating);       // a number from 0 to 10, up to 3 decimals, e.g. 7.5

// Like split_line() in movies.h, but a doubled quote ("") inside quotes is kept as one real quote mark.
std::vector<std::string> parse_csv_line(const std::string &line);

// concats the row into MD5 for data integrity checks
std::string row_md5(const std::vector<std::string> &fields);

// The three CRUD operations. Returns "" on success, otherwise it failed.
// The scratch csv is written FIRST, the vector only changes if the write worked.
std::string add_movie(std::vector<Movie> &movies, const std::string &title, const std::string &release_date, const std::string &genre, const std::string &rating, const std::string &scratch_path, bool sabotage = false);
std::string update_movie(std::vector<Movie> &movies, int id, const std::string &title, const std::string &release_date, const std::string &genre, const std::string &rating, const std::string &scratch_path);
std::string delete_movie(std::vector<Movie> &movies, int id, const std::string &scratch_path);

// Data validation: checks each row of the scratch csv against its md5 and gives back the ids of the rows that don't match.
// Rows with no md5 on them can't be checked, so they are left out.
std::vector<int> find_damaged_ids(const std::string &scratch_path);
// Repairing a damaged row just works its md5 out again (the values are kept as they are). "" = worked.
std::string repair_movie(int id, const std::string &scratch_path);

// Runs find_damaged_ids on the scratch copy of csv_name, then asks about each damaged movie: drop or repair?
// search_box = main's search box, each damaged movie's title is put in it so the developer can see it in the list
// parent = the window the question pops up over, refresh = main's search (called before each question)
void check_for_damage(std::vector<Movie> &movies, QWidget *parent, QLineEdit *search_box, const std::string &csv_name,
                      std::function<void()> refresh);

// Opens the "Manage Movies" window. Defined in crud.cpp.
// Takes the movies by reference (&) so changes affect main's list, so it's not a copy.
//
// results  = main.cpp table (selected row is what Update / Delete act upon)
// csv_name = "movies.csv", kept as a reference so the window follows main incase the csv gets switched.
// refresh  = main's search, so the table updates adn redraws after a change
void crud_main(std::vector<Movie> &movies, QTableWidget *results, const std::string &csv_name, std::function<void()> refresh);

void update_ascensions_of_movies(std::vector<Movie> &movies, const std::string &algo_choice, const bool &ascending);

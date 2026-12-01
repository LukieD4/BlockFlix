#pragma once
#include "movies.h"

// Opens the "Manage Movies" window. Defined in crud.cpp.
// Takes the movies by reference (&) so changes affect main's list, not a copy.
void crud_main(std::vector<Movie> &movies);

void update_ascensions_of_movies(std::vector<Movie> &movies, const std::string &algo_choice, const bool &ascending);
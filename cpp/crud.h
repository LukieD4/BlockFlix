#pragma once
#include "movies.h"

// Opens the "Manage Movies" window. Defined in crud.cpp.
// Takes the movies by reference (&) so changes affect main's list, not a copy.
void crud_main(std::vector<Movie> &movies);

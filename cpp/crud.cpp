#include "crud.h"
#include "clock.h"

#include <algorithm>
#include <climits>
#include <ctime>
#include <fstream>

#include "includes.h"
#include <QCryptographicHash>
#include <QCheckBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QLabel>
#include <QMessageBox>

#pragma region Crud Logic

namespace {

// Spaces at the start / end are not part of the value, "  Heat " becomes "Heat".
std::string trim(const std::string &text) {
    size_t first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return "";
    }
    size_t last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

// A field with a comma, quote or line break has to sit inside quotes
std::string quote_csv_field(const std::string &field) {
    if (field.find_first_of(",\"\r\n") == std::string::npos) {
        return field;
    }
    std::string quoted = "\"";
    for (char c : field) {
        if (c == '"') {
            quoted += "\"\"";
        } else {
            quoted += c;
        }
    }
    return quoted + "\"";
}

// Turns 7 values into one line of the csv, with the md5 on the end.
// The md5 on the end is worked out from the fields, unless one is given (only sabotage does that, with "0").
std::string make_csv_line(const std::vector<std::string> &fields, const std::string &md5 = "") {
    std::string line;
    for (const std::string &field : fields) {
        line += quote_csv_field(field) + ",";
    }
    return line + (md5.empty() ? row_md5(fields) : md5);
}

// Every line of the file (header included) as text. false if the file can't be opened.
bool read_lines(const std::string &path, std::vector<std::string> &lines) {
    std::ifstream in(path);
    if (!in) {
        return false;
    }
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();                         // the dataset has Windows line endings
        }
        lines.push_back(line);
    }
    return true;
}

// Replaces the whole file with these lines
bool write_lines(const std::string &path, const std::vector<std::string> &lines) {
    std::ofstream out(path, std::ios::trunc);
    if (!out) {
        return false;
    }
    for (const std::string &line : lines) {
        out << line << "\n";
    }
    out.flush();
    return out.good();
}

// Position of the movie with this id in the vector, -1 if it isn't there
// Linear search: looks at each movie in turn, so O(n).
int find_movie_index(const std::vector<Movie> &movies, int id) {
    for (size_t i = 0; i < movies.size(); i++) {
        if (movies[i].id == id) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

// Position of this movie's line in the file, -1 if it isn't there. Also O(n).
// The id is the first column, so the line starts with "id,".
int find_line_index(const std::vector<std::string> &lines, int id) {
    const std::string start = std::to_string(id) + ",";
    for (size_t i = 1; i < lines.size(); i++) {      // starts at 1, line 0 is the header
        if (lines[i].compare(0, start.size(), start) == 0) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

}  // namespace


std::vector<std::string> parse_csv_line(const std::string &line) {
    std::vector<std::string> pieces;
    std::string current;
    bool in_quotes = false;

    for (size_t i = 0; i < line.size(); i++) {
        char c = line[i];
        if (c == '"' && in_quotes && i + 1 < line.size() && line[i + 1] == '"') {
            current += '"';                           // "" inside quotes is one quote mark in the value
            i++;
        } else if (c == '"') {
            in_quotes = !in_quotes;                   // entering or leaving quotes
        } else if (c == ',' && !in_quotes) {
            pieces.push_back(current);                // end of a piece
            current = "";
        } else {
            current += c;
        }
    }
    pieces.push_back(current);
    return pieces;
}


std::string validate_title(const std::string &title) {
    if (title.empty()) {
        return "Title cannot be empty.";
    }
    if (title.size() > 200) {
        return "Title is too long (200 characters at most).";
    }
    // our loader (split_line) throws quotes away, so a title with one would change when it is reloaded
    if (title.find_first_of("\"\r\n") != std::string::npos) {
        return "Title cannot contain double quotes or line breaks.";
    }
    return "";
}

std::string validate_release_date(const std::string &date) {
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') {
        return "Release date must look like YYYY-MM-DD.";
    }
    for (size_t i = 0; i < date.size(); i++) {
        if (i != 4 && i != 7 && (date[i] < '0' || date[i] > '9')) {
            return "Release date must look like YYYY-MM-DD.";
        }
    }

    int year  = std::stoi(date.substr(0, 4));         // safe, they are all digits and there are only 4
    int month = std::stoi(date.substr(5, 2));
    int day   = std::stoi(date.substr(8, 2));

    std::time_t now = std::time(nullptr);
    int current_year = std::localtime(&now)->tm_year + 1900;   // tm_year counts from 1900

    if (year > current_year) { return "Year cannot be later than this year.";}
    if (month < 1 || month > 12) { return "Month must be between 01 and 12."; }
    if (day < 1 || day > 31) { return "Day must be between 01 and 31."; }
    return "";
}

std::string validate_genre(const std::string &genre) {
    if (genre.empty()) {
        return "Choose at least one genre.";
    }
    // a movie can have several genres, written like "Action, Drama". Each one has to be a real genre.
    std::vector<std::string> seen;
    for (const std::string &piece : parse_csv_line(genre)) {      // cuts at each comma
        std::string name = trim(piece);
        if (std::find(GENRES.begin(), GENRES.end(), name) == GENRES.end()) {
            return "Unknown genre: " + name;
        }
        if (std::find(seen.begin(), seen.end(), name) != seen.end()) {
            return "Genre listed twice: " + name;
        }
        seen.push_back(name);
    }
    return "";
}

std::string validate_rating(const std::string &rating) {
    const std::string message = "Rating must be a number from 0 to 10, e.g. 7.5.";

    // split at the dot: "8.473" -> whole "8", decimals "473"
    size_t dot = rating.find('.');
    std::string whole = rating.substr(0, dot);
    std::string decimals = (dot == std::string::npos) ? "" : rating.substr(dot + 1);

    if (whole.empty() || whole.size() > 2) {
        return message;
    }
    if (dot != std::string::npos && (decimals.empty() || decimals.size() > 3)) {
        return message;
    }
    for (char c : whole + decimals) {                 // digits only, so no minus sign, letters or a second dot
        if (c < '0' || c > '9') {
            return message;
        }
    }
    if (whole.size() > 1 && whole[0] == '0') {        // "05" is not how the dataset writes numbers
        return message;
    }
    if (std::stof(rating) > 10) {                     // safe: it has been checked to be a plain number
        return "Rating cannot be more than 10.";
    }
    return "";
}


// Qt already has MD5 built in!! :D so we don't need to write our own.
static std::string md5_hex(const std::string &text) {
    QByteArray hash = QCryptographicHash::hash(QByteArray::fromStdString(text), QCryptographicHash::Md5);
    return hash.toHex().toStdString();
}

std::string row_md5(const std::vector<std::string> &fields) {
    std::string joined;
    for (const std::string &field : fields) {
        joined += field;
    }
    return md5_hex(joined);
}


std::string add_movie(std::vector<Movie> &movies, const std::string &title, const std::string &release_date,
                      const std::string &genre, const std::string &rating, const std::string &scratch_path,
                      bool sabotage)
{
    const std::string clean_title = trim(title);
    const std::string clean_date  = trim(release_date);
    const std::string clean_genre = trim(genre);
    const std::string clean_rating = trim(rating).empty() ? "0" : trim(rating);   // no rating given = 0

    std::string problem = validate_title(clean_title);
    if (problem.empty()) problem = validate_release_date(clean_date);
    if (problem.empty()) problem = validate_genre(clean_genre);
    if (problem.empty()) problem = validate_rating(clean_rating);
    if (!problem.empty()) {
        return problem;
    }

    // next id = biggest id + 1, a full pass over the list so O(n)
    int new_id = 1;
    for (const Movie &m : movies) {
        if (m.id >= new_id) {
            if (m.id == INT_MAX) {
                return "No free id is left.";
            }
            new_id = m.id + 1;
        }
    }

    // a new movie has no popularity or votes yet, so those are 0
    // (sabotage writes the row with its md5 set to 0 on purpose, so the md5 check will flag it)
    std::string line = make_csv_line({std::to_string(new_id), clean_title, clean_date, "0", clean_rating, "0", clean_genre},
                                     sabotage ? "0" : "");

    std::ofstream out(scratch_path, std::ios::app);   // app = add to the end of the file, nothing else is rewritten
    if (!out) {
        return "Could not write " + scratch_path + ". Nothing was added.";
    }
    out << line << "\n";
    out.flush();
    if (!out.good()) {
        return "Could not write " + scratch_path + ". Nothing was added.";
    }

    Movie movie;
    movie.id = new_id;
    movie.title = clean_title;
    movie.release_date = clean_date;
    movie.vote_average = std::stof(clean_rating);
    movie.genres = clean_genre;
    movies.push_back(movie);                          // lands at the end, so the list is no longer sorted
    return "";
}

std::string update_movie(std::vector<Movie> &movies, int id, const std::string &title,
                         const std::string &release_date, const std::string &genre,
                         const std::string &rating, const std::string &scratch_path)
{
    const std::string new_title = trim(title);
    const std::string new_date  = trim(release_date);
    const std::string new_genre = trim(genre);
    const std::string new_rating = trim(rating);

    if (new_title.empty() && new_date.empty() && new_genre.empty() && new_rating.empty()) {
        return "Nothing to update: fill in at least one field.";
    }
    // only the fields that were filled in get checked, the rest are kept as they are
    std::string problem;
    if (!new_title.empty()) problem = validate_title(new_title);
    if (problem.empty() && !new_date.empty()) problem = validate_release_date(new_date);
    if (problem.empty() && !new_genre.empty()) problem = validate_genre(new_genre);
    if (problem.empty() && !new_rating.empty()) problem = validate_rating(new_rating);
    if (!problem.empty()) {
        return problem;
    }

    int index = find_movie_index(movies, id);
    if (index < 0) {
        return "That movie no longer exists.";
    }

    std::vector<std::string> lines;
    if (!read_lines(scratch_path, lines)) {
        return "Could not read " + scratch_path + ".";
    }
    int line_index = find_line_index(lines, id);
    if (line_index < 0) {
        return "That movie is not in " + scratch_path + ".";
    }

    // only this one line is rebuilt. Popularity, rating and votes stay as the original text, so they are
    // not rounded, and the md5 is worked out again because the row has changed.
    std::vector<std::string> fields = parse_csv_line(lines[line_index]);
    if (fields.size() < CSV_TOTAL_COLUMNS) {
        return "That row in " + scratch_path + " is damaged.";
    }
    fields.resize(CSV_TOTAL_COLUMNS);                 // drops the old md5 on the end
    if (!new_title.empty()) fields[1] = new_title;
    if (!new_date.empty())  fields[2] = new_date;
    if (!new_rating.empty()) fields[4] = new_rating;
    if (!new_genre.empty()) fields[6] = new_genre;
    lines[line_index] = make_csv_line(fields);

    if (!write_lines(scratch_path, lines)) {          // O(n): the whole file is written out again
        return "Could not write " + scratch_path + ". Nothing was updated.";
    }

    if (!new_title.empty()) movies[index].title = new_title;       // only what changed, the rest stays as loaded
    if (!new_date.empty())  movies[index].release_date = new_date;
    if (!new_rating.empty()) movies[index].vote_average = std::stof(new_rating);
    if (!new_genre.empty()) movies[index].genres = new_genre;
    return "";
}

std::string delete_movie(std::vector<Movie> &movies, int id, const std::string &scratch_path)
{
    int index = find_movie_index(movies, id);
    if (index < 0) {
        return "That movie no longer exists.";
    }

    std::vector<std::string> lines;
    if (!read_lines(scratch_path, lines)) {
        return "Could not read " + scratch_path + ".";
    }
    int line_index = find_line_index(lines, id);
    if (line_index < 0) {
        return "That movie is not in " + scratch_path + ".";
    }

    lines.erase(lines.begin() + line_index);          // everything after it shifts up one, O(n)
    if (!write_lines(scratch_path, lines)) {
        return "Could not write " + scratch_path + ". Nothing was deleted.";
    }

    movies.erase(movies.begin() + index);
    return "";
}


std::vector<int> find_damaged_ids(const std::string &scratch_path)
{
    std::vector<int> damaged;
    std::vector<std::string> lines;
    if (!read_lines(scratch_path, lines)) {
        return damaged;
    }

    for (size_t i = 1; i < lines.size(); i++) {       // starts at 1, line 0 is the header
        std::vector<std::string> fields = parse_csv_line(lines[i]);
        if (fields.size() <= CSV_TOTAL_COLUMNS) {
            continue;                                 // no md5 on this row, so there is nothing to check it against
        }
        const std::string stored_md5 = fields[CSV_TOTAL_COLUMNS];
        fields.resize(CSV_TOTAL_COLUMNS);
        if (row_md5(fields) == stored_md5) {
            continue;                                 // fine
        }

        // the id has to be plain digits to be able to find the row again
        const std::string &id_text = fields[0];
        if (id_text.empty() || id_text.size() > 9 || id_text.find_first_not_of("0123456789") != std::string::npos) {
            continue;
        }
        damaged.push_back(std::stoi(id_text));
    }
    return damaged;                                   // a full pass over the file, with one md5 each, so O(n)
}

std::string repair_movie(int id, const std::string &scratch_path)
{
    std::vector<std::string> lines;
    if (!read_lines(scratch_path, lines)) {
        return "Could not read " + scratch_path + ".";
    }
    int line_index = find_line_index(lines, id);
    if (line_index < 0) {
        return "That movie is not in " + scratch_path + ".";
    }

    std::vector<std::string> fields = parse_csv_line(lines[line_index]);
    if (fields.size() < CSV_TOTAL_COLUMNS) {
        return "That row in " + scratch_path + " is too damaged to repair.";
    }
    fields.resize(CSV_TOTAL_COLUMNS);                 // the wrong md5 is thrown away
    lines[line_index] = make_csv_line(fields);        // and a new one is worked out from the values

    if (!write_lines(scratch_path, lines)) {
        return "Could not write " + scratch_path + ". Nothing was repaired.";
    }
    return "";
}

#pragma endregion



void crud_main(std::vector<Movie> &movies, QTableWidget *results,
               const std::string &csv_name, std::function<void()> refresh)
{
    QWidget *window = new QWidget;
    window->setAttribute(Qt::WA_DeleteOnClose);   // frees up the memory after the user closes it
    window->setWindowTitle("BlockFlix - Manage Movies");
    window->resize(500, 500);

    QVBoxLayout *layout = new QVBoxLayout(window);

    QLineEdit *title_input = new QLineEdit;
    QLineEdit *date_input  = new QLineEdit;
    date_input->setPlaceholderText("YYYY-MM-DD"); // ISO8601
    QLineEdit *rating_input = new QLineEdit;
    rating_input->setPlaceholderText("0 to 10, e.g. 7.5");   // the same scale as vote_average in the csv

    // genres are ticked instead of picked from a dropdown, so a movie can have several. 3 boxes per row.
    const int GENRE_COLUMNS = 3;
    QWidget *genre_box = new QWidget;
    QGridLayout *genre_grid = new QGridLayout(genre_box);
    std::vector<QCheckBox *> genre_checks;        // same order as GENRES, so genre_checks[i] is GENRES[i]
    for (size_t i = 0; i < GENRES.size(); i++) {
        QCheckBox *check = new QCheckBox(QString::fromStdString(GENRES[i]));
        genre_grid->addWidget(check, static_cast<int>(i) / GENRE_COLUMNS, static_cast<int>(i) % GENRE_COLUMNS);
        genre_checks.push_back(check);
    }

    // neat label boxes
    QFormLayout *form = new QFormLayout;
    form->addRow("Title:", title_input);
    form->addRow("Release:", date_input);
    form->addRow("Rating:", rating_input);
    form->addRow("Genres:", genre_box);
    layout->addLayout(form);

    QPushButton *add_btn    = new QPushButton("Add");
    QPushButton *update_btn = new QPushButton("Update");
    QPushButton *delete_btn = new QPushButton("Delete");
    QCheckBox *sabotage_check = new QCheckBox("dbg: Sabotage");

    QHBoxLayout *button_row = new QHBoxLayout;
    button_row->addWidget(add_btn);
    button_row->addWidget(update_btn);
    button_row->addWidget(delete_btn);
    layout->addLayout(button_row);
    layout->addWidget(sabotage_check);

    // status line at the bottom
    QLabel *status = new QLabel(QString("%1 movies loaded").arg(movies.size()));
    layout->addWidget(status);

    // The id of the movie selected in main's table, or -1 if nothing is selected.
    // search() in main.cpp stores each movie's id on its title cell (Qt::UserRole).
    auto selected_id = [=]() -> int {
        int row = results->currentRow();
        if (row < 0 || results->item(row, 0) == nullptr) {
            return -1;
        }
        return results->item(row, 0)->data(Qt::UserRole).toInt();
    };

    // If a movie is already selected in main's list, its title, release date, rating and genres are filled in
    int selected_index = find_movie_index(movies, selected_id());
    if (selected_index >= 0) {
        const Movie &selected = movies[selected_index];
        title_input->setText(QString::fromStdString(selected.title));
        date_input->setText(QString::fromStdString(selected.release_date));
        rating_input->setText(QString::number(selected.vote_average, 'g', 7));   // 7 digits, so 8.473 stays 8.473
        for (const std::string &piece : parse_csv_line(selected.genres)) {       // "Action, Drama" -> Action | Drama
            for (size_t i = 0; i < GENRES.size(); i++) {
                if (GENRES[i] == trim(piece)) {
                    genre_checks[i]->setChecked(true);
                }
            }
        }
    }

    // The ticked genres joined like the csv has them, e.g. "Action, Drama", or "" if none are ticked
    auto chosen_genre = [=]() -> std::string {
        std::string joined;
        for (size_t i = 0; i < genre_checks.size(); i++) {
            if (genre_checks[i]->isChecked()) {
                if (!joined.empty()) {
                    joined += ", ";
                }
                joined += GENRES[i];
            }
        }
        return joined;
    };

    // Shows how it went on the status line, with how long it took
    auto show_result = [=](const std::string &problem, const QString &done, const Clock &clock) {
        if (problem.empty()) {
            Clock timer = clock;                      // elapsed() is not const, so use a copy
            status->setText(done + QString(" (%1 ms)").arg(timer.elapsed() * 1000.0, 0, 'f', 3));
        } else {
            status->setText(QString::fromStdString(problem));
        }
    };

    QObject::connect(add_btn, &QPushButton::clicked, [=, &movies, &csv_name]() {
        Clock clock;
        clock.start();
        bool sabotage = sabotage_check->isChecked();
        std::string problem = add_movie(movies, title_input->text().toStdString(),
                                        date_input->text().toStdString(), chosen_genre(),
                                        rating_input->text().toStdString(), "scratch_" + csv_name, sabotage);
        show_result(problem, (sabotage ? "Added sabotaged entry" : "Added entry") + title_input->text().trimmed(), clock);
        if (problem.empty()) {
            sabotage_check->setChecked(false);        // so it can't be left on by accident
            title_input->clear();
            date_input->clear();
            rating_input->clear();
            for (QCheckBox *check : genre_checks) {
                check->setChecked(false);
            }
            refresh();                                // main redraws its table
        }
    });

    QObject::connect(update_btn, &QPushButton::clicked, [=, &movies, &csv_name]() {
        int id = selected_id();
        if (id < 0) {
            status->setText("Select a movie in the main list first.");
            return;
        }
        Clock clock;
        clock.start();
        std::string problem = update_movie(movies, id, title_input->text().toStdString(),
                                           date_input->text().toStdString(), chosen_genre(),
                                           rating_input->text().toStdString(), "scratch_" + csv_name);
        show_result(problem, "Updated", clock);
        if (problem.empty()) {
            refresh();
        }
    });

    QObject::connect(delete_btn, &QPushButton::clicked, [=, &movies, &csv_name]() {
        int id = selected_id();
        if (id < 0) {
            status->setText("Select a movie in the main list first.");
            return;
        }
        QString title = results->item(results->currentRow(), 0)->text();
        QMessageBox::StandardButton answer = QMessageBox::question(
            window, "Delete movie", "Delete \"" + title + "\" from this session's copy?\nThe original csv is not changed.",
            QMessageBox::Yes | QMessageBox::No);
        if (answer != QMessageBox::Yes) {
            return;
        }
        Clock clock;
        clock.start();
        std::string problem = delete_movie(movies, id, "scratch_" + csv_name);
        show_result(problem, "Deleted \"" + title + "\"", clock);
        if (problem.empty()) {
            refresh();
        }
    });

    window->show();
}




// Asks what to do about each damaged movie. Only the first few are asked about at a time,
// so a badly damaged file can't bury the user in windows.
void check_for_damage(std::vector<Movie> &movies, QWidget *parent, QLineEdit *search_box, const std::string &csv_name,
                      std::function<void()> refresh)
{
    const std::string scratch_path = "scratch_" + csv_name;
    const size_t MAX_ASKED = 10;
    std::vector<int> damaged = find_damaged_ids(scratch_path);

    for (size_t i = 0; i < damaged.size() && i < MAX_ASKED; i++) {
        int id = damaged[i];
        int index = find_movie_index(movies, id);
        QString title = (index >= 0) ? QString::fromStdString(movies[index].title) : QString("id %1").arg(id);

        // puts the title in the search box. The signals are blocked so this doesn't start another search
        search_box->blockSignals(true);
        search_box->setText(title);
        search_box->blockSignals(false);
        refresh();                                    // runs the search now, so the list behind the window shows it

        QMessageBox box(parent);
        box.setIcon(QMessageBox::Warning);
        box.setWindowTitle("Damaged entry");
        box.setText("\"" + title + "\" movie entry is damaged, would you like to drop the entry or repair it?");
        QPushButton *drop_btn   = box.addButton("Drop", QMessageBox::DestructiveRole);
        QPushButton *repair_btn = box.addButton("Repair", QMessageBox::AcceptRole);
        box.addButton("Ignore", QMessageBox::RejectRole);   // does nothing (so does closing the window)
        box.exec();

        std::string problem;
        if (box.clickedButton() == drop_btn) {
            problem = delete_movie(movies, id, scratch_path);   // removes the row from the csv and the list
        } else if (box.clickedButton() == repair_btn) {
            problem = repair_movie(id, scratch_path);           // just works the md5 out again
        }
        if (!problem.empty()) {
            QMessageBox::warning(parent, "Could not fix the entry", QString::fromStdString(problem));
        }
    }

    if (damaged.size() > MAX_ASKED) {
        QMessageBox::information(parent, "More damaged entries",
                                 QString("%1 more damaged entries were not asked about.")
                                     .arg(static_cast<int>(damaged.size() - MAX_ASKED)));
    }
}


#pragma region Sortings Algos

void bubble_sort_AZZA(std::vector<Movie> &movies, bool ascending)
{
    int m = movies.size();
    for (int i = 0; i < m - 1; ++i) {
        for (int j = 0; j < m - i - 1; ++j) {
            if ((ascending && movies[j].title > movies[j + 1].title) ||
                (!ascending && movies[j].title < movies[j + 1].title)) {
                std::swap(movies[j], movies[j + 1]);
            }
        }
    }
}


void merge_sort_AZZA0_halves(std::vector<Movie> &movies, int left, int mid, int right, bool ascending)
{
    std::vector<Movie> merged;              // the combined, sorted result
    merged.reserve(right - left + 1);       // reserve space up front so it doesn't keep resizing

    int i = left;                           // front of the left half
    int j = mid + 1;                        // front of the right half

    // takes whichever front movie should come first, until one half runs out.
    // <= / >= means that equal titles keep their original order (a "stable" sort).
    while (i <= mid && j <= right) {
        bool take_left = ascending ? (movies[i].title <= movies[j].title)
                                   : (movies[i].title >= movies[j].title);
        if (take_left) {
            merged.push_back(movies[i]);
            i++;
        } else {
            merged.push_back(movies[j]);
            j++;
        }
    }

    // one half is empty; whatever is left in the other is already in order, hurray!
    while (i <= mid)   { merged.push_back(movies[i]); i++; }
    while (j <= right) { merged.push_back(movies[j]); j++; }

    // copy the result back over the original section
    for (int k = 0; k < (int)merged.size(); k++) {
        movies[left + k] = merged[k];
    }
}

void merge_sort_AZZA1_range(std::vector<Movie> &movies, int left, int right, bool ascending)
{
    if (left >= right) {
        return;                             // 0 or 1 movie: already sorted, stop splitting
    }

    int mid = left + (right - left) / 2;    // middle index (safe from overflows, unlike (left+right)/2)

    merge_sort_AZZA1_range(movies, left, mid, ascending);        // sort left half
    merge_sort_AZZA1_range(movies, mid + 1, right, ascending);   // sort right half
    merge_sort_AZZA0_halves(movies, left, mid, right, ascending);     // joins them
}

void merge_sort_AZZA(std::vector<Movie> &movies, bool ascending)
{
    int m = movies.size();
    merge_sort_AZZA1_range(movies, 0, m - 1, ascending);
}



void update_ascensions_of_movies(std::vector<Movie> &movies, const std::string &algo_choice, const bool &ascending)
{
    if (algo_choice == "Bubble Sort") {
        bubble_sort_AZZA(movies, ascending);
    } else if (algo_choice == "Merge Sort") {
        merge_sort_AZZA(movies, ascending);
    }
}

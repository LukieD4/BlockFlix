#include "includes.h"
#include "crud.h"

#include <QFormLayout>
#include <QLabel>

void crud_main(std::vector<Movie> &movies)
{
    QWidget *window = new QWidget;
    window->setAttribute(Qt::WA_DeleteOnClose);   // frees up the memory after the user closes it
    window->setWindowTitle("BlockFlix - Manage Movies");
    window->resize(500, 500);

    QVBoxLayout *layout = new QVBoxLayout(window);

    QLineEdit *title_input = new QLineEdit;
    QLineEdit *date_input  = new QLineEdit;
    date_input->setPlaceholderText("YYYY-MM-DD");
    QComboBox *genre_input = new QComboBox;
    for (const std::string &genre : GENRES) {
        genre_input->addItem(QString::fromStdString(genre));
    }

    // neat label boxes
    QFormLayout *form = new QFormLayout;
    form->addRow("Title:", title_input);
    form->addRow("Release:", date_input);
    form->addRow("Genre:", genre_input);
    layout->addLayout(form);

    QPushButton *add_btn    = new QPushButton("Add");
    QPushButton *update_btn = new QPushButton("Update");
    QPushButton *delete_btn = new QPushButton("Delete");

    QHBoxLayout *button_row = new QHBoxLayout;
    button_row->addWidget(add_btn);
    button_row->addWidget(update_btn);
    button_row->addWidget(delete_btn);
    layout->addLayout(button_row);

    // status line at the bottom
    QLabel *status = new QLabel(QString("%1 movies loaded").arg(movies.size()));
    layout->addWidget(status);

    // placeholders for the mo
    QObject::connect(add_btn, &QPushButton::clicked, [=, &movies]() {
        // TODO: build a Movie from the inputs and movies.push_back(...) it
        status->setText("Add clicked: " + title_input->text());
    });

    QObject::connect(update_btn, &QPushButton::clicked, [=, &movies]() {
        // TODO: find the movie and change its fields
        status->setText("Update clicked");
    });

    QObject::connect(delete_btn, &QPushButton::clicked, [=, &movies]() {
        // TODO: find the movie and erase it from the vector
        status->setText("Delete clicked");
    });

    window->show();
    // No app.exec() here: main.cpp's app.exec() already runs every window.
}





#pragma region Sortings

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
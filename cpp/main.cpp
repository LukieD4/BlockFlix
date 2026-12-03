#include "includes.h"
#include "movies.h"
#include "crud.h"
#include "clock.h"

#include <chrono>      // provides more accurate times than epoch
#include <iostream>
#include <vector>



using namespace std;

struct Node {
    int value;
    Node *next_node_ptr;
};


int test() {
    // Pointer in RAM holding no address yet, but holds the value of nullptr (points to nothing)
    Node *head = nullptr;

    // "8 bytes" on 64-bit systems, "4 bytes" on 32-bit systems. Interesting.
    std::cout << "Size of nullptr: " << sizeof(nullptr) << "\n";


    for (int i=1; i<=3; i++) {
        Node *n = new Node; // adds a new Node to memory, n holds its address

        n->value = i; // -> follows the pointer
        n->next_node_ptr = head; // new node points what was the first node
        head = n; // points at the new node
    }

    for (Node *cur = head; cur != nullptr; cur = cur->next_node_ptr) {
        std::cout << cur->value << "\n";    // prints 3, 2, 1
    }

    return 0;
}


int main(int argc, char *argv[])
{
    // debug: boot time
    Clock startup_clock;
    startup_clock.start();

    //
    QApplication app(argc, argv);

    // our storage method: a vector holding every Movie for us
    // std::vector<Movie> movies = load_scratch_movies_csv("movies_10k.csv");
    std::vector<Movie> movies = load_scratch_movies_csv("movies_70k.csv");

    // algorithm defauls
    std::string algo_choice = "Bubble Sort";  // default algorithm

    // qt window setup
    QWidget window;
    window.setWindowTitle("BlockFlix");
    window.resize(600, 400);

    QVBoxLayout *layout = new QVBoxLayout(&window);
    QLineEdit *search_box = new QLineEdit;
    QListWidget *results = new QListWidget;
    search_box->setPlaceholderText("Search movies...");

    // dropdown list of movie genres
    QComboBox *genre_dropdown = new QComboBox;
    genre_dropdown->addItem("All Genres");
    for (const std::string &genre : GENRES) {
        genre_dropdown->addItem(QString::fromStdString(genre));
    }

    // dropdown list of ascending orders
    QComboBox *ascension_dropdown = new QComboBox;
    ascension_dropdown->addItem("Sort by");
    ascension_dropdown->addItem("A to Z");
    ascension_dropdown->addItem("Z to A");

    // third entry to top row
    QPushButton *submit_btn = new QPushButton;
    submit_btn->setText("Submit");

    // fourth top row
    QPushButton *manage_btn = new QPushButton;
    manage_btn->setText("Manage");

    // debug timing
    QTextEdit *debug_timing_text = new QTextEdit;
    debug_timing_text->setReadOnly(true);
    debug_timing_text->setText("tba");
    debug_timing_text->setFixedHeight(25); // set a fixed height for the debug text area

    // debug dropdown csv
    QComboBox *csv_dropdown = new QComboBox;
    csv_dropdown->addItem("dbg: CSV");
    csv_dropdown->addItem("movies_10k.csv");
    csv_dropdown->addItem("movies_70k.csv");

    // debug algo csv
    QComboBox *algo_dropdown = new QComboBox;
    algo_dropdown->addItem("dbg: Algo");
    algo_dropdown->addItem("Bubble Sort");
    algo_dropdown->addItem("Merge Sort");

    // add the widgets
    // top row: just the search box, so it gets the full width
    QHBoxLayout *top_row = new QHBoxLayout;   // widgets sit left to right
    top_row->addWidget(search_box);
    top_row->addWidget(submit_btn);

    // second row: buttons and dropdowns
    QHBoxLayout *controls_row = new QHBoxLayout;
    controls_row->addWidget(manage_btn);
    controls_row->addWidget(ascension_dropdown);
    controls_row->addWidget(genre_dropdown);
    controls_row->addWidget(csv_dropdown);    // change csv
    controls_row->addWidget(algo_dropdown);   // change algo
    controls_row->addStretch();               // empty space on the right pushes everything left

    layout->addLayout(top_row);               // rows stack top to bottom in the vertical layout
    layout->addLayout(controls_row);
    layout->addWidget(results);               // the results list goes underneath the row
    layout->addWidget(debug_timing_text);  




    // Fills the list with every movie whose title contains the typed text
    auto search = [&](const QString &inputQuery, const QString &genreFilter = "All Genres") {

        Clock search_clock;
        search_clock.start();

        results->clear();
        int shown = 0;

        for (const Movie &m : movies) {
            QString title = QString::fromStdString(m.title);
            QString genre = QString::fromStdString(m.genres);
            if (title.contains(inputQuery, Qt::CaseInsensitive) && (genreFilter == "All Genres" || genre == genreFilter)) {
                results->addItem(title);
                shown++;
            }
        }

        double seconds = search_clock.elapsed();   // e.g. 0.027360
        double ms = seconds * 1000.0;              // e.g. 27.360

        debug_timing_text->setText(
            QString("Search took %1 ms (%2s) for %3 results")
                .arg(ms, 0, 'f', 3)           // fills %1, 3 dp
                .arg(seconds, 0, 'f', 6)      // fills %2, 6 dp
                .arg(shown));                 // fills %3, entries in search

        std::cout << "\nSearch time: "+std::to_string(seconds) + "s";
    };

    // Changes the CSV file being used
    QObject::connect(csv_dropdown, &QComboBox::currentTextChanged, [&](const QString &choice) {
        movies = load_scratch_movies_csv(choice.toStdString());
        search(search_box->text());
    });

    // Connects "Manage" to the new CRUD window 
    QObject::connect(manage_btn, &QPushButton::clicked, [&]() {
        // summons new window
        crud_main(movies);
    });

    // Suggests the sort algorithm
    QObject::connect(algo_dropdown, &QComboBox::currentTextChanged, [&](const QString &choice) {
        if (choice.toStdString() == "dbg: Algo") { return; } else { // ignores the first entry
            algo_choice = choice.toStdString();
        }
    });

    // Refreshes list WITH the applied sort algorithm
    QObject::connect(ascension_dropdown, &QComboBox::currentTextChanged, [&](const QString &choice) {
        Clock ascension_clock;
        ascension_clock.start();

        bool ascending = (choice == "A to Z");
        
        update_ascensions_of_movies(movies, algo_choice, ascending);
        search(search_box->text());

        std::cout << "\nSorting time: "+ascension_clock.elapsed_str();
    });

    // Refreshes list WITH the applied sort algorithm
    QObject::connect(genre_dropdown, &QComboBox::currentTextChanged, [&](const QString &choice) {
        Clock genre_dropdown_clock;
        genre_dropdown_clock.start();
        
        search(search_box->text(), choice);
        std::cout << "\nSorting time: "+genre_dropdown_clock.elapsed_str();
    });

    // Run the search every time the text in the box changes
    QObject::connect(submit_btn, &QPushButton::clicked, [&]() {
        search(search_box->text(), genre_dropdown->currentText());
    });
    search("");                               // fill the list once at the start



    // presents the qt window
    window.show();
    // debug: boot time end
    std::cout << "\nApp launch time: "+startup_clock.elapsed_str();
    return app.exec();
}

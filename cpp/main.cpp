#include "includes.h"
#include <QCheckBox>
#include <QFileInfo>
#include <QMessageBox>
#include <QSignalBlocker>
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


// Tells the user the csv couldn't be found, and where the app looked for it
void show_missing_csv_error(QWidget *parent, const std::string &csv_name)
{
    QString full_path = QFileInfo(QString::fromStdString(csv_name)).absoluteFilePath();
    QMessageBox::critical(parent, "CSV file not found",
        "BlockFlix failed to open \"" + QString::fromStdString(csv_name) + "\".\n\n");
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
    std::string csv_name = "movies_10k.csv";    // which csv is loaded, crud needs to know the matching scratch_ file
    bool csv_opened = true;
    std::vector<Movie> movies = load_scratch_movies_csv(csv_name, &csv_opened);
    if (!csv_opened) {
        show_missing_csv_error(nullptr, csv_name);
    }

    // algorithm defauls
    std::string algo_choice = "Bubble Sort";  // default algorithm

    // qt window setup
    QWidget window;
    window.setWindowTitle("BlockFlix");
    window.resize(600, 400);

    QVBoxLayout *layout = new QVBoxLayout(&window);
    QLineEdit *search_box = new QLineEdit;
    QTableWidget *results = new QTableWidget(0, 3);
    results->horizontalHeader()->hide();
    results->verticalHeader()->hide();
    results->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    results->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Fixed);
    results->setColumnWidth(2, results->fontMetrics().horizontalAdvance(QString("\u2B50").repeated(5) + "5.0 ") + 24);
    results->setEditTriggers(QAbstractItemView::NoEditTriggers);
    results->setSelectionBehavior(QAbstractItemView::SelectRows);
    results->setShowGrid(false);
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
    debug_timing_text->setFixedHeight(25);

    // debug dropdown csv
    QComboBox *csv_dropdown = new QComboBox;
    csv_dropdown->addItem("dbg: CSV");
    csv_dropdown->addItem("movies_10k.csv");
    csv_dropdown->addItem("movies_70k.csv");
    csv_dropdown->addItem("movies_500k_dups.csv");
    csv_dropdown->addItem("movies_1000k_dups.csv");

    // debug algo csv
    QComboBox *algo_dropdown = new QComboBox;
    algo_dropdown->addItem("dbg: Algo");
    algo_dropdown->addItem("Bubble Sort");
    algo_dropdown->addItem("Merge Sort");

    // debug verify: when ticked, every search first checks each row's md5 (see check_for_damage in crud.cpp)
    QCheckBox *verify_check = new QCheckBox("Verify");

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
    controls_row->addWidget(verify_check);    // md5 check on every search
    controls_row->addStretch();               // empty space on the right pushes everything left

    layout->addLayout(top_row);               // rows stack top to bottom in the vertical layout
    layout->addLayout(controls_row);
    layout->addWidget(results);               // the results list goes underneath the row
    layout->addWidget(debug_timing_text);  




    // the row that was clicked last, so clicking it again can deselect it (-1 = none)
    int last_clicked_row = -1;

    // Fills the list with every movie whose title contains the typed text
    auto fill_list = [&](const QString &query, const QString &genreFilter) {

        last_clicked_row = -1;                                  // the list is about to be rebuilt, so nothing is selected
        Clock search_clock;
        search_clock.start();

        results->setRowCount(0);                                // replaces results->clear()
        results->setRowCount(static_cast<int>(movies.size()));  // upper bound, trimmed after the loop
        int shown = 0;

        for (const Movie &m : movies) {
            QString title = QString::fromStdString(m.title);
            QString genre = QString::fromStdString(m.genres);
            QString release_date = QString::fromStdString(m.release_date);
            if (title.contains(query, Qt::CaseInsensitive) && (genreFilter == "All Genres" || genre == genreFilter)) {
                QTableWidgetItem *title_item = new QTableWidgetItem(title);
                title_item->setData(Qt::UserRole, m.id);                    // hidden id, so crud knows which movie this row is
                results->setItem(shown, 0, title_item);                     // title in the left column
                results->setItem(shown, 1, new QTableWidgetItem(release_date)); // release date in the middle column ISO8601
                // add stars to the end of the title based on the rating, vote_average is 0-10, so we'll divide 2 to make 5 the max.
                QString stars = "";
                for (int i = 1; i <= m.vote_average / 2.0; i++) {          // a whole star each time the rating reaches n+1
                    stars += "⭐";
                }
                stars = stars + QString::number(m.vote_average / 2.0, 'f', 1) + QString(" ");
                QTableWidgetItem *stars_item = new QTableWidgetItem(stars);
                stars_item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);   // rating pushed to the right-hand column
                results->setItem(shown, 2, stars_item);
                shown++;
            }
        }
        results->setRowCount(shown);

        double seconds = search_clock.elapsed();   // e.g. 0.027360
        double ms = seconds * 1000.0;              // e.g. 27.360

        debug_timing_text->setText(
            QString("Search took %1 ms (%2s) for %3 results")
                .arg(ms, 0, 'f', 3)           // fills %1, 3 dp
                .arg(seconds, 0, 'f', 6)      // fills %2, 6 dp
                .arg(shown));                 // fills %3, entries in search

        std::cout << "\nSearch time: "+std::to_string(seconds) + "s";
    };

    // Runs a search. With Verify ticked, every row's md5 is checked first, so anything dropped is already gone
    // when the list is filled. fill_list is what check_for_damage uses to show the damaged movie behind its window.
    auto search = [&](const QString &inputQuery, const QString &genreFilter = "All Genres") {
        QString query = inputQuery;
        if (verify_check->isChecked()) {
            Clock verify_clock;
            verify_clock.start();
            check_for_damage(movies, &window, search_box, csv_name,
                             [&]() { fill_list(search_box->text(), genre_dropdown->currentText()); });
            std::cout << "\nVerify time: " + verify_clock.elapsed_str();
            query = search_box->text();             // a damaged movie's title may have been put in the box
        }
        fill_list(query, genreFilter);
    };

    // Clicking the selected row a second time deselects it
    QObject::connect(results, &QTableWidget::cellClicked, [&](int row, int) {
        if (row == last_clicked_row) {
            results->clearSelection();
            results->setCurrentCell(-1, -1);        // crud reads the current row, so that has to be cleared too
            last_clicked_row = -1;
        } else {
            last_clicked_row = row;
        }
    });

    // Changes the CSV file being used
    QObject::connect(csv_dropdown, &QComboBox::currentTextChanged, [&](const QString &choice) {
        if (choice == "dbg: CSV") { return; }       // ignores the first entry
        bool opened = true;
        std::vector<Movie> loaded = load_scratch_movies_csv(choice.toStdString(), &opened);
        if (!opened) {
            show_missing_csv_error(&window, choice.toStdString());
            // keeps the current csv and puts the dropdown back without firing this again
            QSignalBlocker blocker(csv_dropdown);
            int previous = csv_dropdown->findText(QString::fromStdString(csv_name));
            csv_dropdown->setCurrentIndex(previous >= 0 ? previous : 0);
            return;
        }
        csv_name = choice.toStdString();
        movies = std::move(loaded);
        search(search_box->text());
    });

    // Connects "Manage" to the new CRUD window 
    QObject::connect(manage_btn, &QPushButton::clicked, [&]() {
        // summons new window
        // forwards main's table, the csv name and a refresh to crud
        crud_main(movies, results, csv_name,
                  [&]() { search(search_box->text(), genre_dropdown->currentText()); });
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

    // Refreshes list WITH the genre filter applied
    QObject::connect(genre_dropdown, &QComboBox::currentTextChanged, [&](const QString &choice) {
        Clock genre_dropdown_clock;
        genre_dropdown_clock.start();
        
        search(search_box->text(), choice);
        std::cout << "\nGenre filtering time: "+genre_dropdown_clock.elapsed_str();
    });

    // Run the search every time the text in the box changes
    QObject::connect(submit_btn, &QPushButton::clicked, [&]() {
        search(search_box->text(), genre_dropdown->currentText());
    });

    QObject::connect(search_box, &QLineEdit::textChanged, [&](const QString &text) {
        // if length is 3 or greater run the search automatically
        if (text.length() >= 3 || text.length() == 0) {
            search(text, genre_dropdown->currentText());
        }
    });
    search(""); //populates



    // presents the qt window
    window.show();
    // debug: boot time end
    std::cout << "\nApp launch time: "+startup_clock.elapsed_str();
    return app.exec();
}

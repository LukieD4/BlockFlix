#include "includes.h"
#include "movies.h"
#include "crud.h"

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
    QApplication app(argc, argv);

    // our storage method: a vector holding every Movie for us
    // std::vector<Movie> movies = load_scratch_movies_csv("movies_10k.csv");
    std::vector<Movie> movies = load_scratch_movies_csv("movies_60k.csv");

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
    ascension_dropdown->addItem("A to Z");
    ascension_dropdown->addItem("Z to A");
    ascension_dropdown->addItem("0 to 9");
    ascension_dropdown->addItem("9 to 0");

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


    // add the widgets
    QHBoxLayout *top_row = new QHBoxLayout;   // widgets sit left to right
    top_row->addWidget(search_box);        //
    top_row->addWidget(submit_btn);        //
    top_row->addWidget(manage_btn);          //
    top_row->addWidget(ascension_dropdown);          //
    top_row->addWidget(genre_dropdown);       // no number set so it only goes as wide as it needs
    layout->addLayout(top_row);               // puts the row into the vertical layout
    layout->addWidget(results);               // the results list goes underneath the row
    layout->addWidget(debug_timing_text);  

    // Fills the list with every movie whose title contains the typed text
    auto search = [&](const QString &text) {

        auto start_poll = std::chrono::steady_clock::now();

        results->clear();
        int shown = 0;

        for (const Movie &m : movies) {
            QString title = QString::fromStdString(m.title);
            if (title.contains(text, Qt::CaseInsensitive)) {
                results->addItem(title);
                shown++;
            }
        }

        auto end_poll = std::chrono::steady_clock::now();
        std::chrono::duration<double, std::milli> elapsed = end_poll - start_poll;
        double ms = elapsed.count();          // e.g. 27.360
        double seconds = ms / 1000.0;         // e.g. 0.027360
        debug_timing_text->setText(
            QString("Search took %1 ms (%2s) for %3 results")
                .arg(ms, 0, 'f', 3)           // fills %1, 3 dp
                .arg(seconds, 0, 'f', 6)      // fills %2, 6 dp
                .arg(shown));                 // fills %3, entries in search
    };

    // Bind manage
    QObject::connect(manage_btn, &QPushButton::clicked, [&]() {
        // summons new window
        crud_main(movies);
    });

    // Run the search every time the text in the box changes
    QObject::connect(submit_btn, &QPushButton::clicked, [&]() {
        search(search_box->text());
    });
    search("");                               // fill the list once at the start

    window.show();
    return app.exec();
}

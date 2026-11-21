#include <QApplication>
#include <QPushButton>

#include <stack>
#include <iostream>

#include <fstream>
#include <filesystem>

using namespace std;

const std::string MOVIES_CSV_FILE = "movies.csv";

struct Node {
    int value;
    Node *next_node_ptr;
};




struct Movie {
    int id = 0; //for future, assign a value as to not set it random data
    std::string title;
    std::string release_date; //uses the ISO 8601 date format (YYYY-MM-DD)
    float popularity;
    float vote_average;
    int vote_count;
    std::string genres;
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





int window_main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QPushButton button("Hello Qt!");
    button.resize(300, 100);
    button.show();

    return app.exec();
}


int main(int argc, char *argv[])
{
    std::ifstream file(MOVIES_CSV_FILE);
    if (!file.is_open()) {
        std::cout << "Failed to open file " << MOVIES_CSV_FILE << "\n";
        return 1;
    }
    window_main(argc, argv);
}
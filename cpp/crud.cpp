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

    // QFormLayout gives neat "Label: [box]" rows
    QFormLayout *form = new QFormLayout;
    form->addRow("Title:", title_input);
    form->addRow("Release:", date_input);
    form->addRow("Genre:", genre_input);
    layout->addLayout(form);

    // --- buttons --------------------------------------------------------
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

    // --- what the buttons do (placeholders for now) ---------------------
    // [&movies] lets the lambda use the vector. Don't use [&] here: the other
    // local pointers are captured by value with [=] so they stay valid after
    // crud_main() has returned.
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

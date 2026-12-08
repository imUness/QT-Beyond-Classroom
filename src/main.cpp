#include "Data.h"
#include "MainWindow.h"

#include <QApplication>
#include <QMessageBox>

// Colors and fonts for the whole app.
static const char* STYLE = R"(
    QMainWindow, QWidget#Page { background: #faf9f6; }
    QWidget { color: #1e1e1c; }

    QWidget#SidebarBox { background: #f2f0ea; border-right: 1px solid #e3e0d8; }
    QLabel#AppName { font-family: Georgia, "Times New Roman", serif; font-size: 20px; }
    QListWidget#Sidebar { background: transparent; border: none; outline: 0; }
    QListWidget#Sidebar::item {
        padding-left: 17px; border: none; border-left: 3px solid transparent;
    }
    QListWidget#Sidebar::item:hover { background: #e9e7e0; }
    QListWidget#Sidebar::item:selected {
        background: #e6e9f0; color: #1f3a68; border-left: 3px solid #1f3a68;
    }

    QLabel#Title { font-family: Georgia, "Times New Roman", serif; font-size: 26px; }
    QLabel#Heading { font-family: Georgia, "Times New Roman", serif; font-size: 19px; }
    QLabel#Muted { color: #6e6b64; }
    QLabel#Section { color: #6e6b64; font-weight: bold; }

    QFrame#Panel { background: white; border: 1px solid #e3e0d8; }

    QListWidget, QTableWidget { background: white; border: 1px solid #e3e0d8; outline: 0; }
    QListWidget::item { padding: 8px 6px; border-bottom: 1px solid #efede7; }
    QListWidget::item:selected { background: #e6e9f0; color: #1e1e1c; }
    QTableWidget::item:selected { background: #e6e9f0; color: #1e1e1c; }
    QHeaderView::section {
        background: #f2f0ea; border: none; border-bottom: 1px solid #e3e0d8;
        padding: 6px; color: #6e6b64; font-weight: bold;
    }

    QPushButton {
        background: white; border: 1px solid #ccc8be; border-radius: 3px; padding: 6px 14px;
    }
    QPushButton:hover { background: #f6f5f1; }
    QPushButton#Primary { background: #1f3a68; color: white; border-color: #1f3a68; }
    QPushButton#Primary:hover { background: #2a4a80; }
    QPushButton#Primary:disabled { background: #a3adbf; border-color: #a3adbf; }
)";

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    app.setStyleSheet(STYLE);

    // DATA_FOLDER is set in CMakeLists.txt and points to the project's data/ folder.
    DataStore data;
    if (!data.load(DATA_FOLDER)) {
        QMessageBox::critical(nullptr, "Beyond the Classroom",
                              QString("Could not read the data files in:\n") + DATA_FOLDER);
        return 1;
    }

    MainWindow window(data);
    window.resize(1100, 700);
    window.show();
    return app.exec();
}

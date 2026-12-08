#include "Account.h"
#include "Data.h"
#include "MainWindow.h"

#include <QApplication>
#include <QColor>
#include <QMessageBox>
#include <QPalette>

// BMCC colors:
//   navy   #1f3a68  (sidebar, main buttons, headings)
//   orange #e8762d  (highlights: selected page, title bars, RSVP, joined clubs)
static const char* STYLE = R"(
    QWidget { color: #1e1e1c; }
    QMainWindow, QStackedWidget#Pages, QDialog { background: #faf9f6; }

    /* ----- sidebar ----- */
    QFrame#SidebarBox { background: #1f3a68; }
    QLabel#AppName { color: white; font-family: Georgia, "Times New Roman", serif; font-size: 21px; }
    QLabel#SideMuted { color: #aebbd2; }
    QListWidget#Sidebar { background: transparent; border: none; outline: 0; }
    QListWidget#Sidebar::item {
        color: #dfe5f0; padding-left: 19px; border: none; border-left: 3px solid transparent;
    }
    QListWidget#Sidebar::item:hover { background: #26457a; }
    QListWidget#Sidebar::item:selected {
        background: #2c4f8a; color: white; border-left: 3px solid #e8762d;
    }

    /* ----- login window ----- */
    QFrame#Brand { background: #1f3a68; }
    QLabel#BrandTitle { color: white; font-family: Georgia, "Times New Roman", serif; font-size: 28px; }
    QLabel#BrandText { color: #dfe5f0; font-size: 14px; }
    QLabel#BrandSmall { color: #aebbd2; }
    QTabWidget::pane { border: none; }
    QTabBar::tab {
        background: transparent; padding: 8px 18px; margin-right: 6px;
        color: #6e6b64; border-bottom: 2px solid transparent; font-weight: bold;
    }
    QTabBar::tab:selected { color: #1f3a68; border-bottom: 2px solid #e8762d; }

    /* ----- text ----- */
    QLabel#Title { font-family: Georgia, "Times New Roman", serif; font-size: 28px; color: #1f3a68; }
    QLabel#Heading { font-family: Georgia, "Times New Roman", serif; font-size: 21px; color: #1f3a68; }
    QLabel#Muted { color: #6e6b64; }
    QLabel#Section { color: #1f3a68; font-weight: bold; }
    QLabel#FieldLabel { color: #6e6b64; font-size: 12px; }
    QLabel#Tag {
        background: #fdeee3; color: #b4551a; border-radius: 3px; padding: 3px 8px; font-weight: bold;
    }
    QFrame#TitleBar { background: #e8762d; }
    QFrame#Divider { background: #e3e0d8; }

    /* ----- boxes ----- */
    QFrame#Panel { background: white; border: 1px solid #e3e0d8; border-radius: 4px; }
    QListWidget, QTableWidget { background: white; border: 1px solid #e3e0d8; outline: 0; }
    QListWidget::item { padding: 10px 8px; border-bottom: 1px solid #efede7; }
    QListWidget::item:selected { background: #e8eef7; color: #1e1e1c; }
    QTableWidget::item:selected { background: #e8eef7; color: #1e1e1c; }
    QHeaderView::section {
        background: #f2f0ea; border: none; border-bottom: 2px solid #e8762d;
        padding: 7px 6px; color: #1f3a68; font-weight: bold;
    }

    QLineEdit, QPlainTextEdit {
        background: white; color: #1e1e1c;
        border: 1px solid #ccc8be; border-radius: 3px; padding: 6px 8px;
    }
    QLineEdit:focus, QPlainTextEdit:focus { border-color: #1f3a68; }
    QLineEdit:disabled, QPlainTextEdit:disabled { background: #f2f0ea; color: #a8a59e; }
    QLineEdit#BigSearch { font-size: 16px; padding: 10px 12px; }

    /* ----- buttons ----- */
    QPushButton {
        background: white; border: 1px solid #ccc8be; border-radius: 3px; padding: 7px 16px;
    }
    QPushButton:hover { background: #f6f5f1; }
    QPushButton#Primary { background: #1f3a68; color: white; border-color: #1f3a68; }
    QPushButton#Primary:hover { background: #2c4f8a; }
    QPushButton#Primary:disabled { background: #a3adbf; border-color: #a3adbf; }
    QPushButton#Accent { background: #e8762d; color: white; border-color: #e8762d; font-weight: bold; }
    QPushButton#Accent:hover { background: #f08a45; }
    QPushButton#Accent:disabled { background: #f3c6a6; border-color: #f3c6a6; }
)";

// Default colors for widgets the stylesheet doesn't cover (drop-downs, checkboxes).
// Without this, macOS and Windows dark mode would turn them black.
static QPalette lightPalette() {
    QPalette palette;
    palette.setColor(QPalette::Window, QColor("#faf9f6"));
    palette.setColor(QPalette::WindowText, QColor("#1e1e1c"));
    palette.setColor(QPalette::Base, Qt::white);
    palette.setColor(QPalette::Text, QColor("#1e1e1c"));
    palette.setColor(QPalette::Button, Qt::white);
    palette.setColor(QPalette::ButtonText, QColor("#1e1e1c"));
    palette.setColor(QPalette::Highlight, QColor("#1f3a68"));
    palette.setColor(QPalette::HighlightedText, Qt::white);
    palette.setColor(QPalette::PlaceholderText, QColor("#9a968e"));
    palette.setColor(QPalette::Disabled, QPalette::Button, QColor("#f2f0ea"));
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor("#a8a59e"));
    palette.setColor(QPalette::Disabled, QPalette::Text, QColor("#a8a59e"));
    return palette;
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    app.setPalette(lightPalette());   // palette first, then the stylesheet on top
    app.setStyleSheet(STYLE);

    // DATA_FOLDER is set in CMakeLists.txt and points to the project's data/ folder.
    DataStore data;
    QString error;
    if (!data.load(DATA_FOLDER, error)) {
        QMessageBox::critical(nullptr, "Beyond the Classroom", "Could not load the data.\n\n" + error);
        return 1;
    }

    // Show the login window, then the main window. Logging out goes back to the login.
    while (true) {
        LoginDialog login(data);
        if (login.exec() != QDialog::Accepted) {
            return 0;   // login window was closed
        }

        MainWindow window(data);
        window.resize(1160, 740);
        window.show();
        app.exec();

        if (!window.loggedOut()) {
            return 0;   // main window was closed normally
        }
    }
}

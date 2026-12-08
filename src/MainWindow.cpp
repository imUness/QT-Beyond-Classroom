#include "MainWindow.h"
#include "Pages.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QStackedWidget>
#include <QVBoxLayout>

MainWindow::MainWindow(DataStore& data, QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Beyond the Classroom");

    // Sidebar
    QWidget* sidebar = new QWidget;
    sidebar->setObjectName("SidebarBox");
    sidebar->setFixedWidth(200);
    QVBoxLayout* sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(0, 22, 0, 16);

    QLabel* appName = new QLabel("Beyond the\nClassroom");
    appName->setObjectName("AppName");
    QLabel* school = new QLabel("BMCC, CUNY");
    school->setObjectName("Muted");
    appName->setContentsMargins(20, 0, 10, 0);
    school->setContentsMargins(20, 2, 10, 0);

    m_sidebar = new QListWidget;
    m_sidebar->setObjectName("Sidebar");
    m_sidebar->addItems({"Clubs", "Events", "Announcements"});
    for (int i = 0; i < m_sidebar->count(); i++) {
        m_sidebar->item(i)->setSizeHint(QSize(0, 36));
    }

    sidebarLayout->addWidget(appName);
    sidebarLayout->addWidget(school);
    sidebarLayout->addSpacing(20);
    sidebarLayout->addWidget(m_sidebar, 1);

    // Pages
    m_clubsPage = new ClubsPage(data);
    m_eventsPage = new EventsPage(data);
    m_announcementsPage = new AnnouncementsPage(data);

    m_pages = new QStackedWidget;
    m_pages->addWidget(m_clubsPage);
    m_pages->addWidget(m_eventsPage);
    m_pages->addWidget(m_announcementsPage);

    QWidget* central = new QWidget;
    QHBoxLayout* layout = new QHBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(sidebar);
    layout->addWidget(m_pages, 1);
    setCentralWidget(central);

    connect(m_sidebar, &QListWidget::currentRowChanged, this, &MainWindow::openPage);
    m_sidebar->setCurrentRow(0);
}

void MainWindow::openPage(int index) {
    // Refresh first, in case something changed on another page.
    if (index == 0) {
        m_clubsPage->refresh();
    } else if (index == 1) {
        m_eventsPage->refresh();
    } else if (index == 2) {
        m_announcementsPage->refresh();
    }
    m_pages->setCurrentIndex(index);
}

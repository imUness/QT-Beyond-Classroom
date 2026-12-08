#include "MainWindow.h"
#include "Account.h"
#include "Pages.h"
#include "SearchPage.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QStackedWidget>
#include <QVBoxLayout>

MainWindow::MainWindow(DataStore& data, QWidget* parent) : QMainWindow(parent), m_data(data) {
    setWindowTitle("Beyond the Classroom");

    // ----- Sidebar -----
    QFrame* sidebar = new QFrame;
    sidebar->setObjectName("SidebarBox");
    sidebar->setFixedWidth(210);
    QVBoxLayout* sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(0, 26, 0, 18);
    sidebarLayout->setSpacing(0);

    QLabel* appName = new QLabel("Beyond the\nClassroom");
    appName->setObjectName("AppName");
    appName->setContentsMargins(22, 0, 10, 0);
    QFrame* bar = new QFrame;
    bar->setObjectName("TitleBar");
    bar->setFixedSize(36, 3);
    QLabel* school = new QLabel("BMCC, CUNY");
    school->setObjectName("SideMuted");
    school->setContentsMargins(22, 0, 10, 0);

    m_sidebar = new QListWidget;
    m_sidebar->setObjectName("Sidebar");
    m_sidebar->addItems({"Clubs", "Events", "Announcements", "Search", "Account"});
    for (int i = 0; i < m_sidebar->count(); i++) {
        m_sidebar->item(i)->setSizeHint(QSize(0, 40));
    }
    m_sidebar->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    m_userLabel = new QLabel;
    m_userLabel->setObjectName("SideMuted");
    m_userLabel->setContentsMargins(22, 0, 10, 0);
    m_userLabel->setWordWrap(true);

    sidebarLayout->addWidget(appName);
    sidebarLayout->addSpacing(10);
    QHBoxLayout* barRow = new QHBoxLayout;
    barRow->setContentsMargins(22, 0, 0, 0);
    barRow->addWidget(bar);
    barRow->addStretch();
    sidebarLayout->addLayout(barRow);
    sidebarLayout->addSpacing(10);
    sidebarLayout->addWidget(school);
    sidebarLayout->addSpacing(28);
    sidebarLayout->addWidget(m_sidebar, 1);
    sidebarLayout->addWidget(m_userLabel);

    // ----- Pages (same order as the sidebar rows) -----
    m_clubsPage = new ClubsPage(data);
    m_eventsPage = new EventsPage(data);
    m_announcementsPage = new AnnouncementsPage(data);
    m_searchPage = new SearchPage(data);
    m_accountPage = new AccountPage(data);

    m_pages = new QStackedWidget;
    m_pages->setObjectName("Pages");
    m_pages->addWidget(m_clubsPage);
    m_pages->addWidget(m_eventsPage);
    m_pages->addWidget(m_announcementsPage);
    m_pages->addWidget(m_searchPage);
    m_pages->addWidget(m_accountPage);

    QWidget* central = new QWidget;
    QHBoxLayout* layout = new QHBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(sidebar);
    layout->addWidget(m_pages, 1);
    setCentralWidget(central);

    connect(m_sidebar, &QListWidget::currentRowChanged, this, &MainWindow::openPage);
    connect(m_searchPage, &SearchPage::openClub, this, &MainWindow::showClub);
    connect(m_accountPage, &AccountPage::logOutRequested, this, &MainWindow::logOut);

    m_sidebar->setCurrentRow(Clubs);
}

void MainWindow::openPage(int index) {
    // Refresh first, in case something changed on another page.
    if (index == Clubs) {
        m_clubsPage->refresh();
    } else if (index == Events) {
        m_eventsPage->refresh();
    } else if (index == Announcements) {
        m_announcementsPage->refresh();
    } else if (index == Search) {
        m_searchPage->refresh();
    } else if (index == Account) {
        m_accountPage->refresh();
    }
    m_pages->setCurrentIndex(index);

    // The name may have changed on the Account page.
    const User* user = m_data.currentUser();
    if (user != nullptr) {
        m_userLabel->setText("Signed in as\n" + user->name);
    }
}

// Called from the Search page: go to Clubs and select that club.
void MainWindow::showClub(int clubId) {
    m_sidebar->setCurrentRow(Clubs);
    m_clubsPage->selectClub(clubId);
}

void MainWindow::logOut() {
    m_data.logOut();
    m_loggedOut = true;
    close();
}

#ifndef SEARCHPAGE_H
#define SEARCHPAGE_H

#include "Data.h"

#include <QWidget>

class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;

// One search box that looks through clubs, events and announcements.
// Double-clicking a result opens its club on the Clubs page.
class SearchPage : public QWidget {
    Q_OBJECT   // needed because this class has its own signal

public:
    SearchPage(DataStore& data, QWidget* parent = nullptr);
    void refresh();

signals:
    void openClub(int clubId);

private:
    void addHeader(const QString& text, int count);
    void addResult(const QString& text, int clubId);
    void resultDoubleClicked(QListWidgetItem* item);

    DataStore& m_data;
    QLineEdit* m_search;
    QListWidget* m_results;
    QLabel* m_summary;
};

#endif

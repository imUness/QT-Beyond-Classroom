#ifndef ACCOUNT_H
#define ACCOUNT_H

#include "Data.h"

#include <QDialog>
#include <QWidget>

class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

// Window shown when the app starts: log in, or create an account.
class LoginDialog : public QDialog {
public:
    LoginDialog(DataStore& data, QWidget* parent = nullptr);

private:
    void logIn();
    void signUp();

    DataStore& m_data;

    QLineEdit* m_loginUser;
    QLineEdit* m_loginPassword;
    QLabel* m_loginError;

    QLineEdit* m_signName;
    QLineEdit* m_signMajor;
    QLineEdit* m_signUser;
    QLineEdit* m_signPassword;
    QLineEdit* m_signPassword2;
    QLabel* m_signError;
};

// Account page inside the main window: profile, activity, password, log out.
class AccountPage : public QWidget {
    Q_OBJECT   // needed because this class has its own signal

public:
    AccountPage(DataStore& data, QWidget* parent = nullptr);
    void refresh();

signals:
    void logOutRequested();

private:
    void saveProfile();
    void changePassword();

    DataStore& m_data;

    QLabel* m_username;
    QLineEdit* m_name;
    QLineEdit* m_major;
    QLabel* m_profileMessage;

    QListWidget* m_clubs;
    QListWidget* m_events;

    QLineEdit* m_oldPassword;
    QLineEdit* m_newPassword;
    QLabel* m_passwordMessage;
};

#endif

#pragma once
#include <QDialog>

class QLineEdit;
class QLabel;
class QTabWidget;

struct UserSession {
    QString role;        // "admin" ou "tech"
    QString displayName;
    bool isAdmin() const { return role == "admin"; }
};

// Portail de connexion : Administrateur ou Technicien / Invité (lecture seule)
class LoginDialog : public QDialog {
    Q_OBJECT
public:
    explicit LoginDialog(QWidget* parent = nullptr);
    UserSession session() const { return m_session; }

private:
    void tryAdmin();
    void enterTech();

    QTabWidget* m_tabs;
    QLineEdit* m_user;
    QLineEdit* m_pass;
    QLineEdit* m_techName;
    QLabel* m_error;
    UserSession m_session;
};

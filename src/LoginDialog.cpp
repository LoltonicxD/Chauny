#include "LoginDialog.h"

#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>

namespace {
// Identifiants administrateur (identiques à la version web)
const char* kAdminUser = "ADMINCHAUNY";
const char* kAdminPass = "ADMIN";
}

LoginDialog::LoginDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("Spectacle Chauny - Connexion");
    setMinimumWidth(420);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 24);
    layout->setSpacing(12);

    auto* logo = new QLabel("🎭 Spectacle Chauny");
    logo->setAlignment(Qt::AlignCenter);
    logo->setStyleSheet("font-size: 20pt; font-weight: 800; color: #e67e22;");
    auto* subtitle = new QLabel("Accès Intranet Régie Technique");
    subtitle->setAlignment(Qt::AlignCenter);
    subtitle->setStyleSheet("color: #95a5a6;");
    layout->addWidget(logo);
    layout->addWidget(subtitle);

    m_error = new QLabel;
    m_error->setStyleSheet("background:#3b1a17; color:#ff8a80; border:1px solid #c0392b; border-radius:6px; padding:8px;");
    m_error->setWordWrap(true);
    m_error->hide();
    layout->addWidget(m_error);

    m_tabs = new QTabWidget;
    layout->addWidget(m_tabs);

    // Onglet Administrateur
    auto* adminPage = new QWidget;
    auto* adminForm = new QFormLayout(adminPage);
    m_user = new QLineEdit;
    m_user->setPlaceholderText("Identifiant");
    m_pass = new QLineEdit;
    m_pass->setPlaceholderText("Mot de passe");
    m_pass->setEchoMode(QLineEdit::Password);
    auto* adminBtn = new QPushButton("Connexion Administrateur");
    adminBtn->setObjectName("primary");
    adminForm->addRow("Identifiant", m_user);
    adminForm->addRow("Mot de passe", m_pass);
    adminForm->addRow(adminBtn);
    connect(adminBtn, &QPushButton::clicked, this, &LoginDialog::tryAdmin);
    connect(m_pass, &QLineEdit::returnPressed, this, &LoginDialog::tryAdmin);
    connect(m_user, &QLineEdit::returnPressed, this, &LoginDialog::tryAdmin);
    m_tabs->addTab(adminPage, "Administrateur");

    // Onglet Technicien
    auto* techPage = new QWidget;
    auto* techLayout = new QVBoxLayout(techPage);
    auto* info = new QLabel("<b>Profil Consultation (Lecture seule) :</b><br>Permet de consulter l'inventaire des "
                            "gélatines LEE (PC 1 kW, PC 2 kW, Rouleau et Découpe), le planning de la saison et "
                            "les PDF joints, sans rien modifier.");
    info->setWordWrap(true);
    info->setStyleSheet("background:#1a2733; border:1px solid #2980b9; border-radius:6px; padding:10px;");
    m_techName = new QLineEdit;
    m_techName->setPlaceholderText("Ex : Régie Lumière");
    auto* techBtn = new QPushButton("Entrer en mode Consultation");
    techBtn->setStyleSheet("background-color:#2980b9; border:none; color:white; font-weight:bold;");
    techLayout->addWidget(info);
    techLayout->addWidget(new QLabel("Prénom ou Poste (optionnel)"));
    techLayout->addWidget(m_techName);
    techLayout->addWidget(techBtn);
    connect(techBtn, &QPushButton::clicked, this, &LoginDialog::enterTech);
    connect(m_techName, &QLineEdit::returnPressed, this, &LoginDialog::enterTech);
    m_tabs->addTab(techPage, "Technicien / Invité");

    connect(m_tabs, &QTabWidget::currentChanged, m_error, &QWidget::hide);
}

void LoginDialog::tryAdmin()
{
    if (m_user->text().trimmed() == kAdminUser && m_pass->text() == kAdminPass) {
        m_session = {"admin", "Administrateur"};
        accept();
    } else {
        m_error->setText("Identifiant ou mot de passe administrateur incorrect.");
        m_error->show();
    }
}

void LoginDialog::enterTech()
{
    const QString name = m_techName->text().trimmed();
    m_session = {"tech", name.isEmpty() ? "Technicien" : name};
    accept();
}

// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "deepindefendersettingsInvoker.h"
#include "gsettingkey.h"

#include <QFile>
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>

class TestSettingsInvoker : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dir;

    // What is on disk, as another process would see it
    QByteArray saved() const
    {
        QFile file(m_dir.filePath("glib-2.0/settings/keyfile"));
        return file.open(QFile::ReadOnly) ? file.readAll() : QByteArray();
    }

private Q_SLOTS:
    void initTestCase()
    {
        // Must be set before GSettings is first used. The user's settings are never touched
        QVERIFY(m_dir.isValid());
        qputenv("GSETTINGS_BACKEND", "keyfile");
        qputenv("XDG_CONFIG_HOME", m_dir.path().toLocal8Bit());
        qputenv("GSETTINGS_SCHEMA_DIR", m_dir.path().toLocal8Bit());
        QCOMPARE(QProcess::execute("glib-compile-schemas",
                                   { "--strict", "--targetdir=" + m_dir.path(), SCHEMA_DIR }),
                 0);
    }

    void readsDefaults()
    {
        DeepinDefenderSettingsInvoker settings(DEEPIN_PC_MANAGER_GSETTING_PATH);
        QCOMPARE(settings.GetValue(SAFETY_SCORE).toInt(), -1);
        QCOMPARE(settings.GetValue("defender-install-time").toString(), QString("-1"));
        QCOMPARE(settings.GetValue(IGNORE_DEV_MODE_CHECKING), QVariant(false));
    }

    void savesValues_data()
    {
        QTest::addColumn<QString>("key");
        QTest::addColumn<QVariant>("value");
        QTest::addColumn<QByteArray>("line");
        QTest::newRow("int") << SAFETY_SCORE << QVariant(85) << QByteArray("safety-score=85");
        QTest::newRow("bool") << IGNORE_AUTO_START_CHECKING << QVariant(true)
                              << QByteArray("ignore-auto-start-checking=true");
        QTest::newRow("string") << CLEANER_LAST_TIME_CLEANED << QVariant("1.5 GB")
                                << QByteArray("cleaner-last-time-cleaned='1.5 GB'");
        QTest::newRow("close") << CLOSE_TYPE << QVariant(1) << QByteArray("close-type=1");
    }

    void savesValues()
    {
        QFETCH(QString, key);
        QFETCH(QVariant, value);
        QFETCH(QByteArray, line);
        {
            DeepinDefenderSettingsInvoker settings(DEEPIN_PC_MANAGER_GSETTING_PATH);
            settings.SetValue(key, value);
        }
        QVERIFY2(saved().contains(line), saved());

        DeepinDefenderSettingsInvoker settings(DEEPIN_PC_MANAGER_GSETTING_PATH);
        QCOMPARE(settings.GetValue(key), value);
    }

    void resetsToDefault()
    {
        DeepinDefenderSettingsInvoker settings(DEEPIN_PC_MANAGER_GSETTING_PATH);
        settings.SetValue(SAFETY_SCORE, 50);
        settings.Reset(SAFETY_SCORE);
        QCOMPARE(settings.GetValue(SAFETY_SCORE).toInt(), -1);
    }

    void rejectsValuesOutOfRange()
    {
        DeepinDefenderSettingsInvoker settings(DEEPIN_PC_MANAGER_GSETTING_PATH);
        settings.SetValue(SAFETY_SCORE, 50);
        settings.SetValue(SAFETY_SCORE, 500);
        QCOMPARE(settings.GetValue(SAFETY_SCORE).toInt(), 50);
    }

    // GSettings would abort the process in both cases
    void survivesUnknownKey()
    {
        DeepinDefenderSettingsInvoker settings(DEEPIN_PC_MANAGER_GSETTING_PATH);
        settings.SetValue("no-such-key", 1);
        settings.Reset("no-such-key");
        QVERIFY(!settings.GetValue("no-such-key").isValid());
    }

    void survivesMissingSchema()
    {
        DeepinDefenderSettingsInvoker settings("com.deepin.no.such.schema");
        settings.SetValue(SAFETY_SCORE, 1);
        settings.Reset(SAFETY_SCORE);
        QVERIFY(!settings.GetValue(SAFETY_SCORE).isValid());
    }
};

QTEST_GUILESS_MAIN(TestSettingsInvoker)

#include "tst_settingsinvoker.moc"

// MIT License
//
// Copyright (c) 2018-2026 Jakub Melka and Contributors
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#include "launchdialog.h"
#include "launchapplication.h"
#include "launchapplicationwidget.h"
#include "ui_launchdialog.h"

#include <QLabel>
#include <QPushButton>

LaunchDialog::LaunchDialog(QWidget* parent)
    : QDialog(parent, Qt::WindowStaysOnTopHint | Qt::Window | Qt::Dialog)
    , ui(new Ui::LaunchDialog)
{
    ui->setupUi(this);
    ui->retranslateUi(this);

    auto addApplication = [this](int row, int column, const char* icon, const QString& title, const QString& description, void (LaunchDialog::*start)())
    {
        LaunchApplicationWidget* widget = new LaunchApplicationWidget(QIcon(icon), title, description, this);
        ui->gridLayout->addWidget(widget, row, column);
        connect(widget, &QPushButton::clicked, this, start);
        return widget;
    };

    LaunchApplicationWidget* editorWidget = addApplication(0, 0, ":/app-editor.svg", tr("Edit"), tr("Read, comment, fill in forms, sign, protect and edit PDF files."), &LaunchDialog::startEditor);
    addApplication(0, 1, ":/app-viewer.svg", tr("View"), tr("A light window for reading and printing."), &LaunchDialog::startViewer);
    addApplication(1, 0, ":/app-pagemaster.svg", tr("Organize pages"), tr("Merge and split files, and move, rotate or remove pages."), &LaunchDialog::startPageMaster);
    addApplication(1, 1, ":/app-diff.svg", tr("Compare"), tr("Find the differences between two versions of a file."), &LaunchDialog::startDiff);

    editorWidget->setDefault(true);
    editorWidget->setFocus();

    layout()->setSizeConstraint(QLayout::SetFixedSize);
}

LaunchDialog::~LaunchDialog()
{
    delete ui;
}

void LaunchDialog::startEditor()
{
    startProgram("Pdf4QtEditor");
}

void LaunchDialog::startViewer()
{
    startProgram("Pdf4QtViewer");
}

void LaunchDialog::startPageMaster()
{
    startProgram("Pdf4QtPageMaster");
}

void LaunchDialog::startDiff()
{
    startProgram("Pdf4QtDiff");
}

void LaunchDialog::startProgram(const QString& program)
{
    if (LaunchApplication::start(program, {}, this))
    {
        close();
    }
}

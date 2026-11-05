#include "dialogs.h"

#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QRegularExpressionValidator>
#include <QSpinBox>
#include <QTextBrowser>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "base/version.h"
#include "controls.h"
#include "disc/amsdos.h"
#include "discpane.h"
#include "icons.h"

namespace tuxdsk {

namespace {

// What the windows of this file share says, translated under its own name.
struct Texts {
    Q_DECLARE_TR_FUNCTIONS(tuxdsk::dialogs)
};

QString bytesText(qint64 bytes)
{
    return Texts::tr("%Ln byte(s)", nullptr, static_cast<int>(bytes));
}

QString hex4(int value)
{
    return QStringLiteral("&%1").arg(value, 4, 16, QLatin1Char('0')).toUpper();
}

// A window's two buttons: the one that does what the window is for, named
// by what it does, and Cancel.
QDialogButtonBox* doOrCancel(QDialog* dialog, const QString& what)
{
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText(what);
    buttons->button(QDialogButtonBox::Ok)->setObjectName("bValidate");
    QObject::connect(buttons, &QDialogButtonBox::accepted, dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, dialog, &QDialog::reject);
    return buttons;
}

// Where a file's name on a disc is typed: eight characters, a dot and
// three, of those a directory can hold.
QLineEdit* nameEdit(const QString& name)
{
    auto* edit = new QLineEdit(name);
    edit->setObjectName("edName");
    edit->setFont(fixedFont());
    edit->setMaxLength(12);
    static const QRegularExpression shape(QStringLiteral("[^\\s<>.,;:=?*\\[\\]]{1,8}(\\.[^\\s<>.,;:=?*\\[\\]]{0,3})?"));
    edit->setValidator(new QRegularExpressionValidator(shape, edit));
    return edit;
}

// The top of a window about one file: its name, large, and a line under it.
QWidget* fileHeading(const QString& name, const QString& below, const char* belowName = "lSummary")
{
    auto* piece = new QWidget;
    auto* title = new QLabel(name);
    title->setObjectName("lFile");
    title->setFont(fixedFont());
    QFont font = title->font();
    font.setBold(true);
    font.setPointSizeF(font.pointSizeF() * 1.3);
    title->setFont(font);
    title->setTextInteractionFlags(Qt::TextSelectableByMouse);
    auto* summary = new QLabel(below);
    summary->setObjectName(belowName);
    summary->setWordWrap(true);
    summary->setTextInteractionFlags(Qt::TextSelectableByMouse);
    summary->setVisible(!below.isEmpty());
    auto* layout = new QVBoxLayout(piece);
    layout->setContentsMargins(0, 0, 0, 6);
    layout->setSpacing(2);
    layout->addWidget(title);
    layout->addWidget(summary);
    return piece;
}

}  // namespace

// ---- ImportDialog --------------------------------------------------------------

ImportDialog::ImportDialog(const QString& name, const QString& cpcName, std::span<const uint8_t> file, QWidget* parent)
    : QDialog(parent)
{
    setObjectName("ImportDialog");
    setWindowTitle(tr("TuxDSK – Add %1").arg(name));
    const std::optional<tuxdsk::AmsdosHeader> header = tuxdsk::amsdosHeader(file);

    auto* found = new QLabel(header ? tr("It has an AMSDOS header.") : tr("It has no AMSDOS header."));
    found->setObjectName("lHeader");
    const QString from = name == cpcName ? bytesText(static_cast<qint64>(file.size()))
                                         : tr("%1, from %2").arg(bytesText(static_cast<qint64>(file.size())), name);

    auto* kind = new QGroupBox(tr("Put it on the disc as"));
    ascii_ = new QRadioButton(tr("&ASCII: its bytes as they are, without a header"));
    ascii_->setObjectName("rbAscii");
    binary_ = new QRadioButton(tr("&Binary: with an AMSDOS header, which says where it loads"));
    binary_->setObjectName("rbBinary");
    // A file is taken for what it looks like.
    (header ? binary_ : ascii_)->setChecked(true);
    load_ = new AddressBox;
    load_->setObjectName("sbStart");
    load_->setValue(header ? header->loadAddress : 0);
    entry_ = new AddressBox;
    entry_->setObjectName("sbEntry");
    entry_->setValue(header ? header->entryAddress : 0);
    auto* addresses = new QWidget;
    auto* form = new QFormLayout(addresses);
    form->setContentsMargins(24, 0, 0, 0);
    form->addRow(tr("&Load address:"), load_);
    form->addRow(tr("E&xecution address:"), entry_);
    const auto follow = [addresses, this] { addresses->setEnabled(binary_->isChecked()); };
    connect(binary_, &QRadioButton::toggled, this, follow);
    follow();
    auto* choices = new QVBoxLayout(kind);
    choices->addWidget(ascii_);
    choices->addWidget(binary_);
    choices->addWidget(addresses);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(fileHeading(cpcName, from));
    layout->addWidget(found);
    layout->addWidget(kind);
    layout->addWidget(doOrCancel(this, tr("Add")));
}

tuxdsk::ImportOptions ImportDialog::options() const
{
    tuxdsk::ImportOptions options;
    options.kind = ascii_->isChecked() ? tuxdsk::ImportKind::Ascii : tuxdsk::ImportKind::Binary;
    options.setAddresses = true;
    options.loadAddress = load_->value();
    options.entryAddress = entry_->value();
    return options;
}

// ---- PropertiesDialog ----------------------------------------------------------

PropertiesDialog::PropertiesDialog(const tuxdsk::DiscFile& file, QWidget* parent)
    : QDialog(parent)
{
    setObjectName("PropertiesDialog");
    setWindowTitle(tr("TuxDSK – Properties of %1").arg(QString::fromStdString(file.name)));

    type_ = new QComboBox;
    type_->setObjectName("cbType");
    for (const tuxdsk::FileType type : {tuxdsk::FileType::Basic, tuxdsk::FileType::ProtectedBasic, tuxdsk::FileType::Binary,
                                        tuxdsk::FileType::ProtectedBinary, tuxdsk::FileType::Ascii})
        type_->addItem(DiscPane::typeText(type), static_cast<int>(type));
    // A type the header says and AMSDOS does not know stays what it is
    // unless another is chosen.
    if (file.type == tuxdsk::FileType::Unknown)
        type_->addItem(DiscPane::typeText(file.type), static_cast<int>(file.type));
    type_->setCurrentIndex(type_->findData(static_cast<int>(file.type)));
    type_->setToolTip(tr("ASCII takes the header away; any other type gives the file one"));
    load_ = new AddressBox;
    load_->setObjectName("sbStart");
    load_->setValue(file.loadAddress);
    entry_ = new AddressBox;
    entry_->setObjectName("sbEntry");
    entry_->setValue(file.entryAddress);
    readOnly_ = new QCheckBox(tr("&Read-only"));
    readOnly_->setObjectName("ckReadOnly");
    readOnly_->setChecked(file.readOnly);
    hidden_ = new QCheckBox(tr("&Hidden from CAT"));
    hidden_->setObjectName("ckHidden");
    hidden_->setChecked(file.hidden);
    // A file without a header has no address to load at.
    const auto follow = [this] {
        const bool header = type() != tuxdsk::FileType::Ascii;
        load_->setEnabled(header);
        entry_->setEnabled(header);
    };
    connect(type_, &QComboBox::currentIndexChanged, this, follow);
    follow();

    const QString summary = tr("User %1 · %2 (%3) · %n record(s)", nullptr, file.records)
                                .arg(file.user)
                                .arg(bytesText(file.length), hex4(file.length));
    auto* attributes = new QHBoxLayout;
    attributes->addWidget(readOnly_);
    attributes->addWidget(hidden_);
    attributes->addStretch(1);
    auto* form = new QFormLayout;
    form->addRow(tr("&Type:"), type_);
    form->addRow(tr("&Load address:"), load_);
    form->addRow(tr("E&xecution address:"), entry_);
    form->addRow(tr("Attributes:"), attributes);
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(fileHeading(QString::fromStdString(file.name), summary));
    layout->addLayout(form);
    layout->addWidget(doOrCancel(this, tr("Apply")));
}

tuxdsk::FileType PropertiesDialog::type() const
{
    return static_cast<tuxdsk::FileType>(type_->currentData().toInt());
}

int PropertiesDialog::loadAddress() const
{
    return load_->value();
}

int PropertiesDialog::entryAddress() const
{
    return entry_->value();
}

bool PropertiesDialog::readOnly() const
{
    return readOnly_->isChecked();
}

bool PropertiesDialog::hidden() const
{
    return hidden_->isChecked();
}

// ---- RenameDialog --------------------------------------------------------------

RenameDialog::RenameDialog(const tuxdsk::DiscFile& file, QWidget* parent)
    : QDialog(parent)
{
    setObjectName("RenameDialog");
    setWindowTitle(tr("TuxDSK – Rename %1").arg(QString::fromStdString(file.name)));
    name_ = nameEdit(QString::fromStdString(file.name));
    name_->setToolTip(tr("Eight letters at most, a dot, and three"));
    user_ = new QSpinBox;
    user_->setObjectName("sbUser");
    user_->setRange(0, 255);
    user_->setValue(file.user);
    auto* hint = new QLabel(tr("User 229 marks erased files: given to a file it erases it, taken from one it brings it back."));
    hint->setObjectName("lHint");
    hint->setWordWrap(true);

    auto* form = new QFormLayout;
    form->addRow(tr("&Name:"), name_);
    form->addRow(tr("&User:"), user_);
    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(hint);
    layout->addWidget(doOrCancel(this, tr("Rename")));
    name_->selectAll();
}

QString RenameDialog::name() const
{
    return name_->text().toUpper();
}

int RenameDialog::user() const
{
    return user_->value();
}

// ---- DiscFilesDialog -----------------------------------------------------------

DiscFilesDialog::DiscFilesDialog(const QString& discName, const std::vector<tuxdsk::DiscFile>& files, QWidget* parent)
    : QDialog(parent)
    , files_(files)
{
    setObjectName("DiscFilesDialog");
    setWindowTitle(tr("TuxDSK – Import from %1").arg(discName));
    auto* what = new QLabel(tr("The files ticked are copied to this disc as they are, with their user and attributes."));
    what->setWordWrap(true);

    list_ = new QTreeWidget;
    list_->setObjectName("lvFiles");
    list_->setRootIsDecorated(false);
    list_->setUniformRowHeights(true);
    list_->setAlternatingRowColors(true);
    list_->setFont(fixedFont());
    list_->setHeaderLabels({tr("Name"), tr("Type"), tr("Size"), tr("User")});
    for (const tuxdsk::DiscFile& file : files_) {
        auto* item = new QTreeWidgetItem(list_);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(0, Qt::Checked);
        item->setText(0, QString::fromStdString(file.name));
        item->setText(1, DiscPane::typeText(file.type));
        item->setText(2, tr("%1 KB").arg(file.kilobytes()));
        item->setText(3, QString::number(file.user));
        for (const int column : {2, 3})
            item->setTextAlignment(column, Qt::AlignRight | Qt::AlignVCenter);
    }
    for (int column = 0; column < list_->columnCount(); ++column)
        list_->resizeColumnToContents(column);
    // The names take the room left.
    list_->header()->setStretchLastSection(false);
    list_->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    connect(list_, &QTreeWidget::itemChanged, this, &DiscFilesDialog::follow);

    count_ = new QLabel;
    count_->setObjectName("lChosen");
    QPushButton* all = pageButton(tr("&All"), "bAll");
    QPushButton* none = pageButton(tr("&None"), "bNone");
    connect(all, &QPushButton::clicked, this, [this] { tickAll(true); });
    connect(none, &QPushButton::clicked, this, [this] { tickAll(false); });
    auto* ticks = new QHBoxLayout;
    ticks->addWidget(all);
    ticks->addWidget(none);
    ticks->addWidget(count_, 1);

    QDialogButtonBox* buttons = doOrCancel(this, tr("Import"));
    validate_ = buttons->button(QDialogButtonBox::Ok);
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(fileHeading(discName, QString(), "lNone"));
    layout->addWidget(what);
    layout->addWidget(list_, 1);
    layout->addLayout(ticks);
    layout->addWidget(buttons);
    resize(480, 440);
    follow();
}

std::vector<tuxdsk::DiscFile> DiscFilesDialog::chosen() const
{
    std::vector<tuxdsk::DiscFile> chosen;
    for (int row = 0; row < list_->topLevelItemCount(); ++row)
        if (list_->topLevelItem(row)->checkState(0) == Qt::Checked)
            chosen.push_back(files_[static_cast<size_t>(row)]);
    return chosen;
}

void DiscFilesDialog::tickAll(bool ticked)
{
    for (int row = 0; row < list_->topLevelItemCount(); ++row)
        list_->topLevelItem(row)->setCheckState(0, ticked ? Qt::Checked : Qt::Unchecked);
}

// What is ticked, and how much room it takes; nothing ticked, nothing to do.
void DiscFilesDialog::follow()
{
    const std::vector<tuxdsk::DiscFile> ticked = chosen();
    int kilobytes = 0;
    for (const tuxdsk::DiscFile& file : ticked)
        kilobytes += file.kilobytes();
    count_->setText(tr("%n file(s) chosen, %1 KB", nullptr, static_cast<int>(ticked.size())).arg(kilobytes));
    validate_->setEnabled(!ticked.empty());
}

// ---- NewDiscDialog -------------------------------------------------------------

NewDiscDialog::NewDiscDialog(bool moreTracks, QWidget* parent)
    : QDialog(parent)
{
    setObjectName("NewDiscDialog");
    setWindowTitle(tr("TuxDSK – New Disc"));
    tracks_ = new QSpinBox;
    tracks_->setObjectName("sbTracks");
    tracks_->setRange(1, moreTracks ? 80 : 42);
    // As many as a CPC's drive reads, and a 3-inch disc holds.
    tracks_->setValue(42);
    format_ = new QComboBox;
    format_->setObjectName("cbFormat");
    format_->addItem(tr("DATA: every track holds files"), static_cast<int>(tuxdsk::DiscFormat::Data));
    format_->addItem(tr("VENDOR: two tracks kept for CP/M"), static_cast<int>(tuxdsk::DiscFormat::Vendor));
    auto* hint = new QLabel(moreTracks ? tr("Up to 80 tracks: files may go past the 42nd, as the settings allow.")
                                       : tr("Up to 42 tracks, as many as a CPC's drive reads."));
    hint->setObjectName("lHint");
    hint->setWordWrap(true);

    auto* form = new QFormLayout;
    form->addRow(tr("&Format:"), format_);
    form->addRow(tr("&Tracks:"), tracks_);
    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(hint);
    layout->addWidget(doOrCancel(this, tr("Create")));
}

int NewDiscDialog::tracks() const
{
    return tracks_->value();
}

tuxdsk::DiscFormat NewDiscDialog::format() const
{
    return static_cast<tuxdsk::DiscFormat>(format_->currentData().toInt());
}

// ---- TilesDialog ---------------------------------------------------------------

TilesDialog::TilesDialog(int count, int width, int height, int address, bool sprites, const QString& name, bool header,
                         QWidget* parent)
    : QDialog(parent)
{
    setObjectName("TilesDialog");
    setWindowTitle(tr("TuxDSK – Copy to the Disc"));
    const QString from = hex4(address);
    // Tiles of the screen's modes go as a window of OCP Art Studio, side
    // by side, which loads at &4000.
    const QString loads = sprites ? from : hex4(0x4000);
    auto* what = new QLabel(sprites ? tr("%n sprite(s) of %1 by %2, from %3: %4 bytes", nullptr, count)
                                          .arg(width)
                                          .arg(height)
                                          .arg(from)
                                          .arg(count * width * height)
                                    : tr("%n tile(s) of %1 bytes by %2 lines, from %3, side by side: "
                                         "an OCP Art Studio window of %4 bytes by %2 lines (.WIN)",
                                         nullptr, count)
                                          .arg(width)
                                          .arg(height)
                                          .arg(from)
                                          .arg(count * width));
    what->setObjectName("lTiles");
    what->setWordWrap(true);
    name_ = nameEdit(name);
    // The address's own '&' is not the sign of a key.
    header_ = new QCheckBox(tr("With an AMSDOS &header: a binary that loads at %1").arg(QLatin1Char('&') + loads));
    header_->setObjectName("ckHeader");
    header_->setToolTip(sprites ? tr("With it, LOAD puts the bytes back where they were; without it, the file is the bytes alone")
                                : tr("With it, the window is as OCP Art Studio saves one; without it, the file is its "
                                     "lines and its size alone"));
    header_->setChecked(header);

    auto* form = new QFormLayout;
    form->addRow(tr("&Name:"), name_);
    form->addRow(QString(), header_);
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(what);
    layout->addLayout(form);
    layout->addWidget(doOrCancel(this, tr("Copy")));
    name_->selectAll();
    name_->setFocus();
}

QString TilesDialog::name() const
{
    return name_->text().toUpper();
}

bool TilesDialog::withHeader() const
{
    return header_->isChecked();
}

// ---- AboutDialog ---------------------------------------------------------------

AboutDialog::AboutDialog(QWidget* parent)
    : QDialog(parent)
{
    setObjectName("AboutDialog");
    setWindowTitle(tr("TuxDSK – About"));

    auto* picture = new QLabel;
    picture->setPixmap(discPicture(64, devicePixelRatioF()));
    picture->setAlignment(Qt::AlignTop);
    auto* text = new QTextBrowser;
    text->setObjectName("tbAbout");
    text->setOpenExternalLinks(true);
    text->setFrameShape(QFrame::NoFrame);

    // The keys of the window, as the desktop writes them.
    const auto key = [](const QKeySequence& sequence) { return sequence.toString(QKeySequence::NativeText).toHtmlEscaped(); };
    const QList<std::pair<QString, QString>> keys = {
        {key(QKeySequence::New), tr("New disc")},
        {key(QKeySequence::Open), tr("Open a disc")},
        {key(QKeySequence::Save), tr("Save")},
        {key(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S)), tr("Save as .DSK or .HFE")},
        {key(QKeySequence(Qt::Key_Insert)), tr("Add files from the computer")},
        {key(QKeySequence(Qt::SHIFT | Qt::Key_Insert)), tr("Import files from another disc")},
        {key(QKeySequence(Qt::CTRL | Qt::Key_E)), tr("Export to the computer")},
        {key(QKeySequence(Qt::Key_Return)) + QStringLiteral(", ") + key(QKeySequence(Qt::Key_F3)), tr("View the file")},
        {key(QKeySequence(Qt::ALT | Qt::Key_Return)), tr("Properties")},
        {key(QKeySequence(Qt::Key_F2)), tr("Rename")},
        {key(QKeySequence::Delete), tr("Delete")},
        {key(QKeySequence(Qt::CTRL | Qt::Key_R)), tr("Run in TuxAPE")},
        {key(QKeySequence(Qt::CTRL | Qt::Key_T)), tr("Sectors")},
    };
    QString table = QStringLiteral("<table cellspacing=\"0\" cellpadding=\"2\">");
    for (const auto& [sequence, what] : keys)
        table += QStringLiteral("<tr><td><b>%1</b>&nbsp;&nbsp;</td><td>%2</td></tr>").arg(sequence, what.toHtmlEscaped());
    table += QStringLiteral("</table>");

    QString html = QStringLiteral("<h2>TuxDSK %1</h2>").arg(QString::fromLatin1(tuxdsk::versionString()));
    html += tr("<p><b>The disc manager of TuxAPE.</b> The files of Amstrad CPC disc images, .DSK and .HFE: added, "
               "exported, renamed, deleted, copied from one disc to another, and seen as listings, code, pictures "
               "or bytes.</p>"
               "<h3>Two discs at once</h3>"
               "<p>The two-discs button, at the bottom of the window, shows a second disc beside the first: files "
               "go from one to the other, and the two discs, or two files, are compared.</p>"
               "<h3>With TuxAPE</h3>"
               "<p>The drive buttons put the disc in drive A: or B: of the emulated CPC, and Run starts the file "
               "chosen there. Sprites and tiles selected in Find Graphics come to the first disc by their menu: "
               "<b>Copy to TuxDSK's Disc</b>.</p>"
               "<h3>For a real CPC</h3>"
               "<p>Save As writes a .DSK file, for emulators, or an .HFE file, which a Gotek or an HxC drive put "
               "in place of a real CPC's drive reads.</p>");
    html += tr("<h3>Keys</h3>") + table;
    html += tr("<h3>The command line</h3>"
               "<p>The program <tt>tuxdsk</tt>, in the plugin's <tt>bin</tt> folder, makes and fills discs from a "
               "terminal: <tt>tuxdsk -C -A*.BIN -Sgame.dsk</tt>. <tt>tuxdsk -help</tt> says more.</p>"
               "<p>TuxDSK is free software, under the MIT License. It includes tables of Z80 instructions and of "
               "protected BASIC published by the iDSK project under the same licence: see the LICENSE file.</p>");
    text->setHtml(html);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    auto* top = new QHBoxLayout;
    top->addWidget(picture);
    top->addWidget(text, 1);
    auto* layout = new QVBoxLayout(this);
    layout->addLayout(top, 1);
    layout->addWidget(buttons);
    resize(600, 600);
}

}  // namespace tuxdsk

#include "discpane.h"

#include <QAction>
#include <QApplication>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMenu>
#include <QMimeData>
#include <QProgressBar>
#include <QPushButton>
#include <QStackedWidget>
#include <QToolBar>
#include <QToolButton>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "contrast.h"
#include "controls.h"
#include "dialogs.h"
#include "disc/amsdos.h"
#include "disc/hfe.h"
#include "disc/names.h"
#include "hostfiles.h"
#include "plugin.h"
#include "preferences.h"
#include "prompts.h"
#include "sectordialog.h"
#include "viewerdialog.h"

namespace tuxdsk {

namespace {

using prompts::Answer;

enum Column { Name, Type, Size, Load, Exec, User, Attributes, Columns };

const int kFileRole = Qt::UserRole;

// The two kinds of file a disc is kept in: a .DSK file, for emulators, and
// an HxC Floppy Emulator's .HFE file, for a real CPC.
QString dskFilter()
{
    return DiscPane::tr("DSK Files (*.dsk *.DSK)");
}

QString hfeFilter()
{
    return DiscPane::tr("HFE Files, for a Gotek or an HxC drive on a real CPC (*.hfe *.HFE)");
}

// Why a file was not read as a disc, in a sentence.
QString notADisc(const QString& path, ImageError error)
{
    const QString file = QDir::toNativeSeparators(path);
    switch (error) {
    case ImageError::None:
        break;
    case ImageError::TooShort:
        return DiscPane::tr("%1 is too short to be a disc image.").arg(file);
    case ImageError::NotDsk:
        return DiscPane::tr("%1 is not a .DSK disc image.").arg(file);
    case ImageError::NoTrack:
        return DiscPane::tr("The disc image %1 has no track.").arg(file);
    case ImageError::TooManyTracks:
        return DiscPane::tr("The disc image %1 has more tracks than its header can list.").arg(file);
    case ImageError::NotHfe:
        return DiscPane::tr("%1 is not an .HFE disc image.").arg(file);
    case ImageError::HfeKind:
        return DiscPane::tr("The .HFE image %1 is of a kind that is not read: only the first, in MFM, is.").arg(file);
    case ImageError::HfeNoTrack:
        return DiscPane::tr("The .HFE image %1 has no track.").arg(file);
    }
    return DiscPane::tr("%1 is not a disc image.").arg(file);
}

// What a disc is read from: either kind.
QString discFilters()
{
    return DiscPane::tr("Disc Images (*.dsk *.DSK *.hfe *.HFE)") + QStringLiteral(";;") + dskFilter() + QStringLiteral(";;")
           + hfeFilter() + QStringLiteral(";;") + DiscPane::tr("All Files (*)");
}

bool namesHfe(const QString& path)
{
    return QFileInfo(path).suffix().compare(QLatin1String("hfe"), Qt::CaseInsensitive) == 0;
}

// The colour of erased files: a red that reads as text on the list's
// rows, light or dark. It is not all that tells them: they say "Erased".
QColor erasedColour(const QPalette& palette)
{
    const QColor red = palette.color(QPalette::Base).lightness() < 128 ? QColor("#FF8A80") : QColor("#B00020");
    return readable(readable(red, palette.color(QPalette::Base)), palette.color(QPalette::AlternateBase));
}

uint8_t typeByte(tuxdsk::FileType type)
{
    switch (type) {
    case tuxdsk::FileType::Basic: return tuxdsk::kAmsdosBasic;
    case tuxdsk::FileType::ProtectedBasic: return tuxdsk::kAmsdosProtectedBasic;
    case tuxdsk::FileType::ProtectedBinary: return tuxdsk::kAmsdosProtectedBinary;
    default: return tuxdsk::kAmsdosBinary;
    }
}

QString noDisc()
{
    return DiscPane::tr("There is no disc: create one or open one first.");
}

}  // namespace

DiscPane::DiscPane(tuxape::PluginHost* host, Preferences* preferences, const ManagerOptions* options, QWidget* parent)
    : QWidget(parent)
    , host_(host)
    , preferences_(preferences)
    , options_(options)
{
    setAcceptDrops(true);

    // ---- The bar of pictograms ----
    tools_ = new QToolBar;
    tools_->setObjectName("tbDisc");
    tools_->setIconSize(QSize(20, 20));
    tools_->setToolButtonStyle(Qt::ToolButtonIconOnly);
    new_ = makeAction(Icon::NewDisc, tr("&New Disc..."), tr("New disc"), QKeySequence::New, "bNew");
    open_ = makeAction(Icon::OpenDisc, tr("&Open Disc..."), tr("Open a .DSK or .HFE disc"), QKeySequence::Open, "bOpen");
    save_ = makeAction(Icon::SaveDisc, tr("&Save"), tr("Save the disc"), QKeySequence::Save, "bSave");
    saveAs_ = makeAction(Icon::SaveDiscAs, tr("Save &As..."), tr("Save the disc as a .DSK or an .HFE file"),
                         QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S), "bSaveAs");
    tools_->addSeparator();
    add_ = makeAction(Icon::AddFiles, tr("&Add Files..."), tr("Add files from the computer"), QKeySequence(Qt::Key_Insert), "bAdd");
    importDisc_ = makeAction(Icon::ImportDisc, tr("&Import from a Disc..."), tr("Import files from another .DSK or .HFE disc"),
                             QKeySequence(Qt::SHIFT | Qt::Key_Insert), "bImportDisc");
    export_ = makeAction(Icon::ExportFiles, tr("&Export..."), tr("Export the files chosen to the computer"),
                         QKeySequence(Qt::CTRL | Qt::Key_E), "bExport");
    tools_->addSeparator();
    view_ = makeAction(Icon::ViewFile, tr("&View"), tr("View the file: listing, code, picture or bytes"),
                       QKeySequence(Qt::Key_F3), "bView");
    properties_ = makeAction(Icon::Properties, tr("&Properties..."), tr("Type, addresses and attributes of the file"),
                             QKeySequence(Qt::ALT | Qt::Key_Return), "bProperties");
    rename_ = makeAction(Icon::Rename, tr("&Rename..."), tr("Rename the files chosen, or change their user"),
                         QKeySequence(Qt::Key_F2), "bRename");
    delete_ = makeAction(Icon::Delete, tr("&Delete..."), tr("Delete the files chosen"), QKeySequence::Delete, "bDelete");
    tools_->addSeparator();
    driveA_ = makeAction(Icon::DriveA, tr("Put in Drive &A:"), tr("Put the disc in drive A: of TuxAPE's CPC"), {}, "bInsertA");
    driveB_ = makeAction(Icon::DriveB, tr("Put in Drive &B:"), tr("Put the disc in drive B: of TuxAPE's CPC"), {}, "bInsertB");
    run_ = makeAction(Icon::Run, tr("R&un in TuxAPE"), tr("Put the disc in drive A: and run the file chosen"),
                      QKeySequence(Qt::CTRL | Qt::Key_R), "bRun");
    // How the disc is shown, at the far end.
    auto* spring = new QWidget;
    spring->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    tools_->addWidget(spring);
    directory_ = makeAction(Icon::Directory, tr("Directory &Entries"), tr("Show the 64 entries of the directory as they are"),
                            {}, "bDirectory", true);
    hexadecimal_ = makeAction(Icon::Hexadecimal, tr("&Hexadecimal"), tr("Show sizes and numbers in hexadecimal"), {},
                              "bHexadecimal", true);
    sectors_ = makeAction(Icon::Sectors, tr("Sec&tors..."), tr("Show the sectors of the disc, track by track"),
                          QKeySequence(Qt::CTRL | Qt::Key_T), "bSectors");

    connect(new_, &QAction::triggered, this, &DiscPane::chooseNew);
    connect(open_, &QAction::triggered, this, &DiscPane::chooseOpen);
    connect(save_, &QAction::triggered, this, &DiscPane::saveDisc);
    connect(saveAs_, &QAction::triggered, this, &DiscPane::chooseSaveAs);
    connect(add_, &QAction::triggered, this, &DiscPane::chooseAdd);
    connect(importDisc_, &QAction::triggered, this, &DiscPane::chooseImportDisc);
    connect(export_, &QAction::triggered, this, &DiscPane::chooseExport);
    connect(view_, &QAction::triggered, this, &DiscPane::viewSelected);
    connect(properties_, &QAction::triggered, this, &DiscPane::showProperties);
    connect(rename_, &QAction::triggered, this, &DiscPane::renameSelected);
    connect(delete_, &QAction::triggered, this, &DiscPane::deleteSelected);
    connect(driveA_, &QAction::triggered, this, [this] { insertInDrive(0); });
    connect(driveB_, &QAction::triggered, this, [this] { insertInDrive(1); });
    connect(run_, &QAction::triggered, this, &DiscPane::runSelected);
    connect(directory_, &QAction::toggled, this, &DiscPane::refresh);
    connect(hexadecimal_, &QAction::toggled, this, &DiscPane::refresh);
    connect(sectors_, &QAction::triggered, this, &DiscPane::showSectors);
    // Without a TuxAPE, as when a test shows the window, there is no drive.
    for (QAction* action : {driveA_, driveB_, run_})
        action->setVisible(host_ != nullptr);

    // ---- The heading: the disc's name, what it is, how full ----
    title_ = new QLabel;
    title_->setObjectName("lTitle");
    title_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    QFont bold = title_->font();
    bold.setBold(true);
    bold.setPointSizeF(bold.pointSizeF() * 1.15);
    title_->setFont(bold);
    unsaved_ = new QLabel(tr("Not saved"));
    unsaved_->setObjectName("lUnsaved");
    unsaved_->setFrameShape(QFrame::StyledPanel);
    unsaved_->setContentsMargins(4, 0, 4, 0);
    unsaved_->setToolTip(tr("The disc has changes that are only in this window: Save writes them to its file"));
    details_ = new QLabel;
    details_->setObjectName("lDetails");
    details_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    // However long what it says, the window stays the width it is.
    details_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    space_ = new QProgressBar;
    space_->setObjectName("pbSpace");
    space_->setFixedWidth(220);
    space_->setTextVisible(true);
    space_->setAlignment(Qt::AlignCenter);
    auto* heading = new QHBoxLayout;
    heading->setContentsMargins(4, 2, 4, 2);
    heading->addWidget(title_);
    heading->addWidget(unsaved_);
    heading->addSpacing(8);
    heading->addWidget(details_, 1);
    heading->addWidget(space_);

    // ---- The list, or the page shown without a disc ----
    list_ = new QTreeWidget;
    list_->setObjectName("lvFiles");
    list_->setRootIsDecorated(false);
    list_->setUniformRowHeights(true);
    list_->setAlternatingRowColors(true);
    list_->setSelectionMode(QAbstractItemView::ExtendedSelection);
    list_->setFont(fixedFont());
    list_->setContextMenuPolicy(Qt::CustomContextMenu);
    list_->setAllColumnsShowFocus(true);
    connect(list_, &QTreeWidget::itemSelectionChanged, this, [this] {
        updateButtons();
        emit changed();
    });
    // A double click, or Return, shows what is in the file.
    connect(list_, &QTreeWidget::itemActivated, this, &DiscPane::viewSelected);
    connect(list_, &QTreeWidget::customContextMenuRequested, this, &DiscPane::showMenu);
    pages_ = new QStackedWidget;
    pages_->addWidget(createEmptyPage());
    pages_->addWidget(list_);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(2);
    layout->addWidget(tools_);
    layout->addLayout(heading);
    layout->addWidget(pages_, 1);
    refresh();
}

QAction* DiscPane::makeAction(Icon icon, const QString& text, const QString& explanation, const QKeySequence& key,
                              const char* buttonName, bool toggle)
{
    auto* action = new QAction(text, this);
    // "bAdd" for the button, "acAdd" for the action.
    action->setObjectName(QStringLiteral("ac") + QLatin1String(buttonName + 1));
    setIcon(action, icon, toggle);
    action->setCheckable(toggle);
    // What the pictogram does, and its key: a bar of pictograms is learnt
    // by its tips.
    action->setToolTip(key.isEmpty() ? explanation
                                     : tr("%1 (%2)").arg(explanation, key.toString(QKeySequence::NativeText)));
    action->setStatusTip(explanation);
    if (!key.isEmpty()) {
        action->setShortcut(key);
        // The keys work on the disc the user is in: each of the two has
        // its own.
        action->setShortcutContext(Qt::WidgetWithChildrenShortcut);
        addAction(action);
    }
    tools_->addAction(action);
    if (QWidget* button = tools_->widgetForAction(action)) {
        button->setObjectName(buttonName);
        button->setAccessibleName(QString(text).remove(QLatin1Char('&')).remove(QStringLiteral("...")));
    }
    return action;
}

QWidget* DiscPane::createEmptyPage()
{
    auto* page = new QWidget;
    page->setObjectName("wNoDisc");
    page->setAutoFillBackground(true);
    page->setBackgroundRole(QPalette::Base);
    auto* picture = new QLabel;
    picture->setObjectName("lNoDiscPicture");
    picture->setPixmap(discPicture(72, devicePixelRatioF()));
    picture->setAlignment(Qt::AlignCenter);
    auto* heading = new QLabel(tr("No disc"));
    QFont font = heading->font();
    font.setBold(true);
    font.setPointSizeF(font.pointSizeF() * 1.4);
    heading->setFont(font);
    heading->setAlignment(Qt::AlignCenter);
    auto* hint = new QLabel(tr("Create a new disc, or open a .DSK or .HFE file.\nA disc image dropped here is opened too."));
    hint->setAlignment(Qt::AlignCenter);
    hint->setWordWrap(true);
    // The two ways to a disc, as buttons with their words: they are what
    // the page is for.
    const auto big = [](QAction* action, const char* name) {
        auto* button = new QToolButton;
        button->setObjectName(name);
        button->setDefaultAction(action);
        button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        button->setIconSize(QSize(20, 20));
        button->setMinimumHeight(34);
        return button;
    };
    auto* buttons = new QHBoxLayout;
    buttons->addStretch(1);
    buttons->addWidget(big(new_, "bEmptyNew"));
    buttons->addSpacing(8);
    buttons->addWidget(big(open_, "bEmptyOpen"));
    buttons->addStretch(1);
    auto* layout = new QVBoxLayout(page);
    layout->addStretch(2);
    layout->addWidget(picture);
    layout->addWidget(heading);
    layout->addWidget(hint);
    layout->addSpacing(12);
    layout->addLayout(buttons);
    layout->addStretch(3);
    return page;
}

QString DiscPane::name() const
{
    if (!disc_)
        return QString();
    return path_.isEmpty() ? tr("New disc") : QFileInfo(path_).fileName();
}

QString DiscPane::typeText(tuxdsk::FileType type)
{
    switch (type) {
    case tuxdsk::FileType::Basic: return tr("BASIC");
    case tuxdsk::FileType::ProtectedBasic: return tr("BASIC, protected");
    case tuxdsk::FileType::Binary: return tr("Binary");
    case tuxdsk::FileType::ProtectedBinary: return tr("Binary, protected");
    case tuxdsk::FileType::Unknown: return tr("Unknown");
    case tuxdsk::FileType::Ascii: return tr("ASCII");
    }
    return QString();
}

// ---- The disc --------------------------------------------------------------------

void DiscPane::setDisc(tuxdsk::CpcDisc disc, const QString& path, bool modified)
{
    disc_ = std::move(disc);
    path_ = path;
    modified_ = modified;
    refresh();
    emit changed();
    list_->setFocus();
}

// The disc was changed: it is to be saved, and shown again.
void DiscPane::touched(const QString& said)
{
    modified_ = true;
    refresh();
    emit changed();
    emit status(said);
}

void DiscPane::newDisc(int tracks, tuxdsk::DiscFormat format)
{
    setDisc(tuxdsk::CpcDisc::formatted(tracks, format), QString(), false);
    emit status(tr("An empty disc of %1 tracks, in the %2 format.").arg(tracks).arg(QLatin1String(tuxdsk::formatName(format))));
}

bool DiscPane::openDisc(const QString& path)
{
    const auto file = readHostFile(path);
    if (!file) {
        prompts::problem(this, tr("%1 cannot be read.").arg(QDir::toNativeSeparators(path)));
        return false;
    }
    // A .DSK file or an .HFE one: what the file starts with says.
    tuxdsk::ImageError reason = tuxdsk::ImageError::None;
    std::optional<tuxdsk::DiscImage> image = tuxdsk::parseDisc(*file, &reason);
    if (!image) {
        prompts::problem(this, notADisc(path, reason));
        return false;
    }
    // A disc whose sectors follow one another is slow on a real drive: the
    // order a CPC formats them in is offered.
    bool interleaved = false;
    if (!image->interleaved()
        && prompts::ask(this, {tr("TuxDSK – Open Disc"),
                               tr("The sectors of %1 follow one another on each track, which a real drive reads slowly.\n"
                                  "Put them in the order a CPC formats them in?")
                                   .arg(QFileInfo(path).fileName()),
                               false, QString()})
               == Answer::Yes) {
        image->interleave();
        interleaved = true;
    }
    setDisc(tuxdsk::CpcDisc(std::move(*image)), QFileInfo(path).absoluteFilePath(), interleaved);
    if (preferences_)
        preferences_->setDiscFolder(QFileInfo(path).absolutePath());
    if (!disc_->hasDirectory())
        prompts::problem(this, tr("%1 is not a DATA, VENDOR or PCW disc: its files cannot be listed, but its sectors can be shown.")
                                   .arg(name()));
    emit status(tr("%1 opened.").arg(name()));
    return true;
}

bool DiscPane::saveDiscAs(const QString& path)
{
    if (!disc_)
        return false;
    // The kind of file is the one its name says: an .HFE file is the disc
    // as a drive reads it, for a Gotek or an HxC drive; any other name is a
    // .DSK file.
    const bool hfe = namesHfe(path);
    if (!writeHostFile(path, hfe ? tuxdsk::hfeFile(disc_->image()) : disc_->image().bytes())) {
        prompts::problem(this, tr("%1 cannot be written.").arg(QDir::toNativeSeparators(path)));
        return false;
    }
    path_ = QFileInfo(path).absoluteFilePath();
    modified_ = false;
    if (preferences_)
        preferences_->setDiscFolder(QFileInfo(path).absolutePath());
    refresh();
    emit changed();
    emit status(hfe ? tr("%1 saved as an HFE file, for a Gotek or an HxC drive on a real CPC.").arg(name())
                    : tr("%1 saved.").arg(name()));
    return true;
}

bool DiscPane::saveDisc()
{
    if (!disc_)
        return false;
    if (path_.isEmpty()) {
        chooseSaveAs();
        return !path_.isEmpty() && !modified_;
    }
    return saveDiscAs(path_);
}

bool DiscPane::mayLeave()
{
    if (!disc_ || !modified_)
        return true;
    return prompts::ask(this, {tr("TuxDSK"), tr("The changes made to %1 are not saved. Discard them?").arg(name()), false,
                               QString()})
           == Answer::Yes;
}

void DiscPane::exchange(DiscPane* other)
{
    std::swap(disc_, other->disc_);
    std::swap(path_, other->path_);
    std::swap(modified_, other->modified_);
    for (DiscPane* pane : {this, other}) {
        pane->refresh();
        emit pane->changed();
    }
}

// ---- Its files ---------------------------------------------------------------------

std::vector<tuxdsk::DiscFile> DiscPane::selectedFiles() const
{
    std::vector<tuxdsk::DiscFile> chosen;
    if (directory_->isChecked())
        return chosen;
    for (int row = 0; row < list_->topLevelItemCount(); ++row) {
        const QTreeWidgetItem* item = list_->topLevelItem(row);
        const int index = item->data(0, kFileRole).toInt();
        if (item->isSelected() && index >= 0 && index < static_cast<int>(files_.size()))
            chosen.push_back(files_[static_cast<size_t>(index)]);
    }
    return chosen;
}

void DiscPane::select(const QStringList& names)
{
    list_->clearSelection();
    if (directory_->isChecked())
        return;
    for (int row = 0; row < list_->topLevelItemCount(); ++row) {
        QTreeWidgetItem* item = list_->topLevelItem(row);
        const int index = item->data(0, kFileRole).toInt();
        // The files that are there: one that was erased is chosen in the
        // list itself.
        if (index >= 0 && index < static_cast<int>(files_.size()) && !files_[static_cast<size_t>(index)].erased
            && names.contains(item->text(Name), Qt::CaseInsensitive))
            item->setSelected(true);
    }
}

// Says why a file did not go on the disc; true if it did.
bool DiscPane::tell(tuxdsk::AddResult result, const QString& name)
{
    switch (result) {
    case tuxdsk::AddResult::Done:
        return true;
    case tuxdsk::AddResult::BadName:
        prompts::problem(this, tr("%1: this name cannot be written in a CPC's directory.").arg(name));
        break;
    case tuxdsk::AddResult::Exists:
        prompts::problem(this, tr("%1 is already on the disc.").arg(name));
        break;
    case tuxdsk::AddResult::NoEntry:
        prompts::problem(this, tr("The directory is full: a disc has 64 entries."));
        break;
    case tuxdsk::AddResult::NoSpace:
        prompts::problem(this, tr("The disc is full."));
        break;
    case tuxdsk::AddResult::NoDisc:
        prompts::problem(this, tr("Files cannot be put on this disc: it is not a DATA, VENDOR or PCW disc."));
        break;
    }
    return false;
}

tuxdsk::AddResult DiscPane::addFile(const QString& path, const tuxdsk::ImportOptions& options, bool replace)
{
    if (!disc_)
        return tuxdsk::AddResult::NoDisc;
    const auto file = readHostFile(path);
    if (!file) {
        prompts::problem(this, tr("%1 cannot be read.").arg(QDir::toNativeSeparators(path)));
        return tuxdsk::AddResult::BadName;
    }
    const std::string name = tuxdsk::cpcName(QFileInfo(path).fileName().toStdString());
    const std::vector<uint8_t> content = tuxdsk::importedFile(name, *file, options);
    tuxdsk::AddResult result;
    const std::optional<tuxdsk::DiscFile> there = name.empty() ? std::nullopt : disc_->find(name);
    if (there && replace) {
        result = disc_->replace(*there, content, options_->blocks());
    } else {
        tuxdsk::AddOptions where;
        where.blocks = options_->blocks();
        result = disc_->add(name, content, where);
    }
    if (result == tuxdsk::AddResult::Done)
        touched(tr("%1 added (%Ln byte(s)).", nullptr, static_cast<int>(content.size())).arg(QString::fromStdString(name)));
    return result;
}

bool DiscPane::addBytes(const QString& name, const std::vector<uint8_t>& content, bool replace)
{
    if (!disc_)
        return false;
    const std::string clean = tuxdsk::cpcName(name.toStdString());
    tuxdsk::AddResult result;
    const std::optional<tuxdsk::DiscFile> there = clean.empty() ? std::nullopt : disc_->find(clean);
    if (there && replace) {
        result = disc_->replace(*there, content, options_->blocks());
    } else {
        tuxdsk::AddOptions where;
        where.blocks = options_->blocks();
        result = disc_->add(clean, content, where);
    }
    if (!tell(result, name))
        return false;
    touched(tr("%1 added (%Ln byte(s)).", nullptr, static_cast<int>(content.size())).arg(QString::fromStdString(clean)));
    select({QString::fromStdString(clean)});
    return true;
}

void DiscPane::addFiles(const QStringList& paths)
{
    if (!disc_) {
        prompts::problem(this, noDisc());
        return;
    }
    if (preferences_ && !paths.isEmpty())
        preferences_->setFileFolder(QFileInfo(paths.first()).absolutePath());
    bool replaceAll = false;
    int added = 0;
    for (qsizetype at = 0; at < paths.size(); ++at) {
        const QString& path = paths[at];
        const QString shown = QFileInfo(path).fileName();
        const auto file = readHostFile(path);
        if (!file) {
            prompts::problem(this, tr("%1 cannot be read.").arg(QDir::toNativeSeparators(path)));
            continue;
        }
        const QString cpcName = QString::fromStdString(tuxdsk::cpcName(shown.toStdString()));

        tuxdsk::ImportOptions options;
        switch (options_->importMode) {
        case ManagerOptions::ForceAscii:
            options.kind = tuxdsk::ImportKind::Ascii;
            break;
        case ManagerOptions::ForceBinary:
            options.kind = tuxdsk::ImportKind::Binary;
            break;
        default: {
            ImportDialog dialog(shown, cpcName, *file, this);
            if (dialog.exec() != QDialog::Accepted) {
                emit status(tr("%n file(s) added.", nullptr, added));
                return;
            }
            options = dialog.options();
            break;
        }
        }
        options.cleanHeader = options_->cleanHeaders;
        // A header counts a file's bytes on 16 bits.
        if (options.kind == tuxdsk::ImportKind::Binary && !tuxdsk::hasAmsdosHeader(*file) && file->size() >= 0x10000
            && prompts::ask(this, {tr("TuxDSK – Add %1").arg(shown),
                                   tr("%1 is larger than 64 KB, more than an AMSDOS header can count. Add it all the same?").arg(shown),
                                   false, QString()})
                   != Answer::Yes)
            continue;

        tuxdsk::AddResult result = addFile(path, options, replaceAll);
        if (result == tuxdsk::AddResult::Exists) {
            const Answer answer = prompts::ask(this, {tr("TuxDSK – Add %1").arg(shown),
                                                      tr("%1 is already on the disc. Replace it?").arg(cpcName),
                                                      at + 1 < paths.size(), QString()});
            if (answer == Answer::Cancel)
                break;
            if (answer == Answer::No)
                continue;
            replaceAll = answer == Answer::YesToAll;
            result = addFile(path, options, true);
        }
        // A disc that is full is full for the files that follow too.
        if (!tell(result, shown) && result != tuxdsk::AddResult::BadName)
            break;
        added += result == tuxdsk::AddResult::Done;
    }
    emit status(tr("%n file(s) added.", nullptr, added));
}

tuxdsk::AddResult DiscPane::putFile(const tuxdsk::DiscFile& file, const std::vector<uint8_t>& records, bool replace)
{
    if (!disc_)
        return tuxdsk::AddResult::NoDisc;
    tuxdsk::AddOptions where;
    // A file that was erased comes back as a file of user 0.
    where.user = file.erased ? 0 : file.user;
    where.readOnly = file.readOnly;
    where.hidden = file.hidden;
    where.blocks = options_->blocks();
    tuxdsk::AddResult result;
    const std::optional<tuxdsk::DiscFile> there = disc_->find(file.name, where.user);
    if (there && replace) {
        result = disc_->replace(*there, records, where.blocks);
        if (result == tuxdsk::AddResult::Done)
            if (const auto now = disc_->find(file.name, where.user))
                disc_->setAttributes(*now, file.readOnly, file.hidden);
    } else {
        result = disc_->add(file.name, records, where);
    }
    if (result == tuxdsk::AddResult::Done)
        touched(tr("%1 copied.").arg(QString::fromStdString(file.name)));
    return result;
}

int DiscPane::putFiles(const tuxdsk::CpcDisc& from, const std::vector<tuxdsk::DiscFile>& files)
{
    if (!disc_) {
        prompts::problem(this, noDisc());
        return 0;
    }
    int put = 0;
    bool replaceAll = false;
    for (size_t at = 0; at < files.size(); ++at) {
        const tuxdsk::DiscFile& file = files[at];
        const QString name = QString::fromStdString(file.name);
        const std::vector<uint8_t> records = from.read(file);
        tuxdsk::AddResult result = putFile(file, records, replaceAll);
        // A file is not put twice on a disc: the user says which stays.
        if (result == tuxdsk::AddResult::Exists) {
            const Answer answer = prompts::ask(this, {tr("TuxDSK – Copy"), tr("%1 is already on the disc. Replace it?").arg(name),
                                                      at + 1 < files.size(), QString()});
            if (answer == Answer::Cancel)
                break;
            if (answer == Answer::No)
                continue;
            replaceAll = answer == Answer::YesToAll;
            result = putFile(file, records, true);
        }
        if (result == tuxdsk::AddResult::NoSpace || result == tuxdsk::AddResult::NoEntry) {
            tell(result, name);
            break;
        }
        if (result != tuxdsk::AddResult::Done) {
            prompts::problem(this, tr("%1 cannot be copied to this disc.").arg(name));
            break;
        }
        ++put;
    }
    return put;
}

int DiscPane::importDisc(const QString& path)
{
    if (!disc_) {
        prompts::problem(this, noDisc());
        return 0;
    }
    const auto file = readHostFile(path);
    if (!file) {
        prompts::problem(this, tr("%1 cannot be read.").arg(QDir::toNativeSeparators(path)));
        return 0;
    }
    tuxdsk::ImageError reason = tuxdsk::ImageError::None;
    std::optional<tuxdsk::DiscImage> image = tuxdsk::parseDisc(*file, &reason);
    if (!image) {
        prompts::problem(this, notADisc(path, reason));
        return 0;
    }
    if (preferences_)
        preferences_->setDiscFolder(QFileInfo(path).absolutePath());
    // The other disc is only read: the order of its sectors does not matter.
    const tuxdsk::CpcDisc other(std::move(*image));
    const QString otherName = QFileInfo(path).fileName();
    if (!other.hasDirectory()) {
        prompts::problem(this, tr("%1 is not a DATA, VENDOR or PCW disc: there are no files to import from it.").arg(otherName));
        return 0;
    }
    const std::vector<tuxdsk::DiscFile> files = other.files();
    if (files.empty()) {
        prompts::problem(this, tr("There is no file on %1.").arg(otherName));
        return 0;
    }
    DiscFilesDialog dialog(otherName, files, this);
    if (dialog.exec() != QDialog::Accepted)
        return 0;
    const int imported = putFiles(other, dialog.chosen());
    emit status(tr("%n file(s) imported from %1.", nullptr, imported).arg(otherName));
    return imported;
}

bool DiscPane::exportFile(const tuxdsk::DiscFile& file, const QString& path)
{
    if (!disc_)
        return false;
    const std::vector<uint8_t> bytes =
        tuxdsk::exportedFile(disc_->read(file), options_->exportHeader, options_->cleanHeaders);
    if (!writeHostFile(path, bytes)) {
        prompts::problem(this, tr("%1 cannot be written.").arg(QDir::toNativeSeparators(path)));
        return false;
    }
    emit status(tr("%1 exported (%Ln byte(s)).", nullptr, static_cast<int>(bytes.size())).arg(QString::fromStdString(file.name)));
    return true;
}

int DiscPane::exportFiles(const std::vector<tuxdsk::DiscFile>& files, const QString& folder)
{
    int written = 0;
    bool replaceAll = false;
    for (size_t at = 0; at < files.size(); ++at) {
        const tuxdsk::DiscFile& file = files[at];
        // A name the computer's folders may not like is the file's all the
        // same: '?' stands for what cannot be printed, and '/' is not one
        // of a directory's characters here.
        QString name = QString::fromStdString(file.name);
        name.replace('/', '_');
        const QString path = QDir(folder).filePath(name);
        if (QFileInfo::exists(path) && !replaceAll) {
            const Answer answer = prompts::ask(this, {tr("TuxDSK – Export"), tr("%1 is already in this folder. Replace it?").arg(name),
                                                      at + 1 < files.size(), QString()});
            if (answer == Answer::Cancel)
                break;
            if (answer == Answer::No)
                continue;
            replaceAll = answer == Answer::YesToAll;
        }
        if (!exportFile(file, path))
            break;
        ++written;
    }
    emit status(tr("%n file(s) exported to %1.", nullptr, written).arg(shownPath(folder)));
    return written;
}

bool DiscPane::renameFile(const tuxdsk::DiscFile& file, const QString& name, int user)
{
    if (!disc_)
        return false;
    const tuxdsk::AddResult result = disc_->rename(file, name.toStdString(), user);
    if (!tell(result, name))
        return false;
    const QString now = QString::fromStdString(tuxdsk::cpcName(name.toStdString()));
    if (user == tuxdsk::kErasedUser && !file.erased)
        touched(tr("%1 erased.").arg(now));
    else if (file.erased && user != tuxdsk::kErasedUser)
        touched(tr("%1 brought back, as a file of user %2.").arg(now).arg(user));
    else
        touched(tr("%1 is now %2, user %3.").arg(QString::fromStdString(file.name), now).arg(user));
    return true;
}

void DiscPane::eraseFile(const tuxdsk::DiscFile& file, bool forGood)
{
    if (!disc_)
        return;
    // A file already erased can only be erased for good.
    disc_->erase(file, forGood || file.erased);
    touched(forGood || file.erased ? tr("%1 deleted for good.").arg(QString::fromStdString(file.name))
                                   : tr("%1 deleted: Rename can still bring it back.").arg(QString::fromStdString(file.name)));
}

bool DiscPane::changeFile(const tuxdsk::DiscFile& file, tuxdsk::FileType type, int loadAddress, int entryAddress,
                          bool readOnly, bool hidden)
{
    if (!disc_ || file.erased)
        return false;
    const bool wantsHeader = type != tuxdsk::FileType::Ascii;
    const bool sameHeader = type == file.type
                            && (!wantsHeader || (loadAddress == file.loadAddress && entryAddress == file.entryAddress));
    if (!sameHeader) {
        std::vector<uint8_t> content = disc_->read(file);
        if (file.hasHeader() && wantsHeader) {
            // A type AMSDOS does not know, left as it is, stays in the header.
            const uint8_t byte = type == tuxdsk::FileType::Unknown ? content[18] : typeByte(type);
            tuxdsk::setAmsdosHeader(content, byte, static_cast<uint16_t>(loadAddress), static_cast<uint16_t>(entryAddress));
        } else if (file.hasHeader()) {
            content = tuxdsk::exportedFile(content, false);
        } else {
            std::vector<uint8_t> headed =
                tuxdsk::makeAmsdosHeader(file.name, typeByte(type), static_cast<uint16_t>(loadAddress),
                                         static_cast<uint16_t>(entryAddress), content.size());
            headed.insert(headed.end(), content.begin(), content.end());
            content = std::move(headed);
        }
        if (!tell(disc_->replace(file, content, options_->blocks()), QString::fromStdString(file.name)))
            return false;
    }
    if (const auto now = disc_->find(file.name, file.user))
        if (now->readOnly != readOnly || now->hidden != hidden)
            disc_->setAttributes(*now, readOnly, hidden);
    touched(tr("%1 changed.").arg(QString::fromStdString(file.name)));
    return true;
}

ViewerDialog* DiscPane::viewFile(const tuxdsk::DiscFile& file)
{
    if (!disc_)
        return nullptr;
    // A screen or a window is seen with the palette that goes with it:
    // the .PAL of its name, as OCP Art Studio saves one.
    std::optional<tuxdsk::ScreenLook> look;
    const size_t dot = file.name.rfind('.');
    if (dot != std::string::npos && (file.name.substr(dot) == ".SCR" || file.name.substr(dot) == ".WIN"))
        if (const auto palette = disc_->find(file.name.substr(0, dot) + ".PAL", file.user))
            look = tuxdsk::lookOfPalette(tuxdsk::exportedFile(disc_->read(*palette), false));
    auto* viewer = new ViewerDialog(file, disc_->read(file), look, preferences_, this);
    viewer->setAttribute(Qt::WA_DeleteOnClose);
    viewer->show();
    return viewer;
}

SectorDialog* DiscPane::showSectors()
{
    if (!disc_)
        return nullptr;
    auto* dialog = new SectorDialog(*disc_, name(), this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->show();
    return dialog;
}

bool DiscPane::insertInDrive(int drive)
{
    if (!disc_ || !host_)
        return false;
    // TuxAPE takes a disc from its file: what is in the list must be there.
    if ((path_.isEmpty() || modified_)
        && (prompts::ask(this, {tr("TuxDSK"), tr("TuxAPE reads a disc from its file: save %1 now?").arg(name()), false, QString()})
                != Answer::Yes
            || !saveDisc()))
        return false;
    const QChar letter = QLatin1Char(drive == 0 ? 'A' : 'B');
    if (!host_->insertDisc(drive, path_)) {
        emit status(tr("TuxAPE did not take %1 in drive %2:.").arg(name()).arg(letter));
        return false;
    }
    emit status(tr("%1 is in drive %2: of TuxAPE.").arg(name()).arg(letter));
    return true;
}

// ---- What the buttons do -----------------------------------------------------------

QString DiscPane::startFolder(bool discs) const
{
    if (discs && !path_.isEmpty())
        return QFileInfo(path_).absolutePath();
    if (!preferences_)
        return QString();
    return discs ? preferences_->discFolder() : preferences_->fileFolder();
}

void DiscPane::chooseNew()
{
    if (!mayLeave())
        return;
    NewDiscDialog dialog(options_->moreTracks, this);
    if (dialog.exec() == QDialog::Accepted)
        newDisc(dialog.tracks(), dialog.format());
}

void DiscPane::chooseOpen()
{
    if (!mayLeave())
        return;
    const QString path = QFileDialog::getOpenFileName(this, tr("Open Disc"), startFolder(true), discFilters());
    if (!path.isEmpty())
        openDisc(path);
}

void DiscPane::chooseSaveAs()
{
    if (!disc_)
        return;
    const QString suggested = path_.isEmpty() ? QDir(startFolder(true)).filePath(QStringLiteral("disc.dsk")) : path_;
    // The two kinds of file are offered; the one the disc is in comes first.
    const QStringList kinds = namesHfe(path_) ? QStringList{hfeFilter(), dskFilter()} : QStringList{dskFilter(), hfeFilter()};
    QString kind;
    const QString path = QFileDialog::getSaveFileName(this, tr("Save Disc"), suggested, kinds.join(QStringLiteral(";;")), &kind);
    if (!path.isEmpty())
        saveDiscAs(savedPath(path, kind == hfeFilter()));
}

// The name a disc is saved under, from the one typed and the kind of file
// chosen: a name without a kind of its own is given that one's.
QString DiscPane::savedPath(const QString& typed, bool hfe)
{
    const QString suffix = QFileInfo(typed).suffix().toLower();
    if (suffix == QLatin1String("dsk") || suffix == QLatin1String("hfe"))
        return typed;
    return typed + (hfe ? QStringLiteral(".hfe") : QStringLiteral(".dsk"));
}

void DiscPane::chooseAdd()
{
    if (!disc_) {
        prompts::problem(this, noDisc());
        return;
    }
    const QStringList paths = QFileDialog::getOpenFileNames(this, tr("Add Files"), startFolder(false), tr("All Files (*)"));
    if (!paths.isEmpty())
        addFiles(paths);
}

void DiscPane::chooseImportDisc()
{
    if (!disc_) {
        prompts::problem(this, noDisc());
        return;
    }
    const QString path = QFileDialog::getOpenFileName(this, tr("Import from a Disc"), startFolder(true), discFilters());
    if (!path.isEmpty())
        importDisc(path);
}

void DiscPane::chooseExport()
{
    const std::vector<tuxdsk::DiscFile> chosen = selectedFiles();
    if (chosen.empty())
        return;
    // One file can be given another name on its way out; several go to a
    // folder under their own.
    if (chosen.size() == 1) {
        const QString suggested = QDir(startFolder(false)).filePath(QString::fromStdString(chosen[0].name));
        const QString path = QFileDialog::getSaveFileName(this, tr("Export"), suggested, tr("All Files (*)"));
        if (path.isEmpty())
            return;
        if (preferences_)
            preferences_->setFileFolder(QFileInfo(path).absolutePath());
        exportFile(chosen[0], path);
        return;
    }
    const QString folder = QFileDialog::getExistingDirectory(this, tr("Export"), startFolder(false));
    if (folder.isEmpty())
        return;
    if (preferences_)
        preferences_->setFileFolder(folder);
    exportFiles(chosen, folder);
}

void DiscPane::renameSelected()
{
    for (const tuxdsk::DiscFile& file : selectedFiles()) {
        // The file as it is now: one renamed before it may have changed it.
        const auto now = disc_->find(file.name, file.user);
        if (!now)
            continue;
        RenameDialog dialog(*now, this);
        if (dialog.exec() != QDialog::Accepted)
            break;
        renameFile(*now, dialog.name(), dialog.user());
    }
}

void DiscPane::deleteSelected()
{
    const std::vector<tuxdsk::DiscFile> chosen = selectedFiles();
    bool all = false;
    bool forGood = false;
    for (size_t at = 0; at < chosen.size(); ++at) {
        const tuxdsk::DiscFile& file = chosen[at];
        if (!all) {
            const Answer answer = prompts::ask(this,
                                               {tr("TuxDSK – Delete"), tr("Delete %1?").arg(QString::fromStdString(file.name)),
                                                at + 1 < chosen.size(), tr("Delete for good: it cannot be brought back")},
                                               &forGood);
            if (answer == Answer::Cancel)
                break;
            if (answer == Answer::No)
                continue;
            all = answer == Answer::YesToAll;
        }
        if (const auto now = disc_->find(file.name, file.user))
            eraseFile(*now, forGood);
    }
}

void DiscPane::showProperties()
{
    const std::vector<tuxdsk::DiscFile> chosen = selectedFiles();
    if (chosen.empty())
        return;
    const tuxdsk::DiscFile& file = chosen.front();
    PropertiesDialog dialog(file, this);
    if (dialog.exec() == QDialog::Accepted)
        changeFile(file, dialog.type(), dialog.loadAddress(), dialog.entryAddress(), dialog.readOnly(), dialog.hidden());
}

void DiscPane::viewSelected()
{
    for (const tuxdsk::DiscFile& file : selectedFiles())
        viewFile(file);
}

void DiscPane::runSelected()
{
    const std::vector<tuxdsk::DiscFile> chosen = selectedFiles();
    if (chosen.empty() || chosen.front().erased || !insertInDrive(0))
        return;
    // In WinAPE's Auto-Type syntax, as TuxAPE takes it.
    host_->autoType(QStringLiteral("run\"%1~RETURN~").arg(QString::fromStdString(chosen.front().name)));
}

void DiscPane::showMenu(const QPoint& where)
{
    QMenu menu(this);
    if (!disc_) {
        menu.addActions({new_, open_});
    } else if (selectedFiles().empty()) {
        // On no file: what puts files on the disc.
        menu.addActions({add_, importDisc_});
    } else {
        menu.addActions({view_, properties_});
        menu.addSeparator();
        menu.addActions({export_, rename_, delete_});
        if (host_) {
            menu.addSeparator();
            menu.addAction(run_);
        }
    }
    menu.exec(list_->viewport()->mapToGlobal(where));
}

// ---- What is shown -----------------------------------------------------------------

QString DiscPane::number(int value, int digits) const
{
    if (hexadecimal_->isChecked())
        return QStringLiteral("&%1").arg(value, digits, 16, QLatin1Char('0')).toUpper();
    return QString::number(value);
}

void DiscPane::refresh()
{
    // What was chosen stays chosen: a file is known by its user and its name.
    const auto key = [](const tuxdsk::DiscFile& file) {
        return QString::number(file.user) + QLatin1Char(':') + QString::fromStdString(file.name);
    };
    QStringList chosen;
    for (const tuxdsk::DiscFile& file : selectedFiles())
        chosen << key(file);

    showHeading();
    pages_->setCurrentIndex(disc_ ? 1 : 0);
    if (directory_->isChecked())
        listDirectory();
    else
        listFiles();
    for (int column = 0; column < list_->columnCount(); ++column)
        list_->resizeColumnToContents(column);
    for (int row = 0; row < list_->topLevelItemCount() && !files_.empty(); ++row) {
        QTreeWidgetItem* item = list_->topLevelItem(row);
        if (chosen.contains(key(files_[static_cast<size_t>(item->data(0, kFileRole).toInt())])))
            item->setSelected(true);
    }
    updateButtons();
}

// The disc's name; its format, its tracks and its sides; and how much of
// it the files take.
void DiscPane::showHeading()
{
    unsaved_->setVisible(disc_ && modified_);
    // Without a disc the page under says so, larger.
    title_->setVisible(disc_.has_value());
    if (!disc_) {
        title_->setText(tr("No disc"));
        title_->setToolTip(QString());
        details_->clear();
        space_->hide();
        return;
    }
    title_->setText(name());
    title_->setToolTip(path_.isEmpty() ? tr("Not saved to a file yet") : QDir::toNativeSeparators(path_));
    const tuxdsk::DiscImage& image = disc_->image();
    QStringList what;
    what << (disc_->hasDirectory() ? QString::fromLatin1(tuxdsk::formatName(disc_->format())) : tr("Unknown format"));
    what << tr("%n track(s)", nullptr, image.tracks());
    if (image.sides() > 1)
        what << tr("two sides, the files of the first");
    if (!disc_->hasDirectory())
        what << tr("sectors only");
    details_->setText(what.join(QStringLiteral(" · ")));
    space_->setVisible(disc_->hasDirectory());
    if (disc_->hasDirectory()) {
        const int used = disc_->usedBlocks();
        const int free = disc_->freeBlocks();
        space_->setRange(0, std::max(used + free, 1));
        space_->setValue(used);
        space_->setFormat(tr("%1 KB used, %2 KB free").arg(used).arg(free));
        space_->setToolTip(tr("A block is a kilobyte; the directory has %1 of its 64 entries in use")
                               .arg([this] {
                                   int inUse = 0;
                                   for (const tuxdsk::DirEntry& entry : disc_->directory())
                                       inUse += !entry.free();
                                   return inUse;
                               }()));
    }
}

void DiscPane::listFiles()
{
    list_->clear();
    list_->setColumnCount(Columns);
    list_->setHeaderLabels({tr("Name"), tr("Type"), tr("Size"), tr("Load"), tr("Exec"), tr("User"), tr("Attributes")});
    list_->headerItem()->setToolTip(Load, tr("Where the file loads, as its AMSDOS header says"));
    list_->headerItem()->setToolTip(Exec, tr("Where the file starts when it is run, as its AMSDOS header says"));
    files_ = disc_ ? disc_->files(true) : std::vector<tuxdsk::DiscFile>();
    const QColor red = erasedColour(palette());
    for (size_t index = 0; index < files_.size(); ++index) {
        const tuxdsk::DiscFile& file = files_[index];
        auto* item = new QTreeWidgetItem(list_);
        item->setData(0, kFileRole, static_cast<int>(index));
        item->setText(Name, QString::fromStdString(file.name));
        item->setText(Type, typeText(file.type));
        // In kilobytes, as the CPC's CAT counts; in bytes, as the header
        // says, when the figures are hexadecimal.
        item->setText(Size, hexadecimal_->isChecked() ? number(file.length) : tr("%1 KB").arg(file.kilobytes()));
        if (file.hasHeader()) {
            item->setText(Load, QStringLiteral("&%1").arg(file.loadAddress, 4, 16, QLatin1Char('0')).toUpper());
            item->setText(Exec, QStringLiteral("&%1").arg(file.entryAddress, 4, 16, QLatin1Char('0')).toUpper());
        }
        item->setText(User, QString::number(file.user));
        QStringList attributes;
        if (file.erased)
            attributes << tr("Erased");
        if (file.readOnly)
            attributes << tr("Read-only");
        if (file.hidden)
            attributes << tr("Hidden");
        item->setText(Attributes, attributes.join(QStringLiteral(", ")));
        for (const int column : {Size, User})
            item->setTextAlignment(column, Qt::AlignRight | Qt::AlignVCenter);
        if (file.erased) {
            for (int column = 0; column < Columns; ++column)
                item->setForeground(column, red);
            item->setToolTip(Name, tr("Erased: Rename brings it back, with another user than 229"));
        }
    }
}

void DiscPane::listDirectory()
{
    list_->clear();
    files_.clear();
    list_->setColumnCount(6);
    list_->setHeaderLabels({tr("Entry"), tr("Name"), tr("User"), tr("Extent"), tr("Records"), tr("Blocks")});
    if (!disc_ || !disc_->hasDirectory())
        return;
    const QColor red = erasedColour(palette());
    const auto entries = disc_->directory();
    for (int index = 0; index < tuxdsk::kDirectoryEntries; ++index) {
        const tuxdsk::DirEntry& entry = entries[static_cast<size_t>(index)];
        auto* item = new QTreeWidgetItem(list_);
        item->setData(0, kFileRole, -1);
        item->setText(0, number(index, 2));
        item->setText(1, QString::fromStdString(tuxdsk::shownName(entry.name)));
        item->setText(2, number(entry.user, 2));
        item->setText(3, number(entry.extent, 2));
        item->setText(4, number(entry.records, 2));
        QStringList blocks;
        for (const uint8_t block : entry.blocks)
            if (block)
                blocks << number(block, 2);
        item->setText(5, blocks.join(' '));
        for (const int column : {0, 2, 3, 4})
            item->setTextAlignment(column, Qt::AlignRight | Qt::AlignVCenter);
        if (entry.free())
            for (int column = 0; column < 6; ++column)
                item->setForeground(column, red);
    }
}

void DiscPane::updateButtons()
{
    const bool disc = disc_.has_value();
    const bool files = disc && disc_->hasDirectory();
    const std::vector<tuxdsk::DiscFile> chosen = selectedFiles();
    const bool some = !chosen.empty();
    save_->setEnabled(disc);
    saveAs_->setEnabled(disc);
    add_->setEnabled(files);
    importDisc_->setEnabled(files);
    export_->setEnabled(some);
    rename_->setEnabled(some);
    delete_->setEnabled(some);
    // What is erased is shown, and is not changed where it lies.
    properties_->setEnabled(some && !chosen.front().erased);
    view_->setEnabled(some);
    sectors_->setEnabled(disc);
    directory_->setEnabled(files);
    hexadecimal_->setEnabled(disc);
    // TuxAPE's drives, when there is a TuxAPE.
    driveA_->setEnabled(disc && host_);
    driveB_->setEnabled(disc && host_);
    run_->setEnabled(some && host_ && !chosen.front().erased);
}

// ---- Files and discs dropped on the list -------------------------------------------

void DiscPane::dragEnterEvent(QDragEnterEvent* event)
{
    if (event->mimeData()->hasUrls())
        event->acceptProposedAction();
}

void DiscPane::dropEvent(QDropEvent* event)
{
    QStringList paths;
    for (const QUrl& url : event->mimeData()->urls())
        if (url.isLocalFile() && QFileInfo(url.toLocalFile()).isFile())
            paths << url.toLocalFile();
    if (paths.isEmpty())
        return;
    event->acceptProposedAction();
    // A disc image is opened; anything else is added to the disc.
    if (paths.size() == 1
        && (QFileInfo(paths.first()).suffix().compare(QLatin1String("dsk"), Qt::CaseInsensitive) == 0 || namesHfe(paths.first()))) {
        if (mayLeave())
            openDisc(paths.first());
        return;
    }
    addFiles(paths);
}

void DiscPane::changeEvent(QEvent* event)
{
    QWidget::changeEvent(event);
    // The look has changed: the pictograms and the red of erased files are
    // drawn for the new one.
    if (event->type() == QEvent::PaletteChange && sectors_) {
        refreshIcons(this);
        if (auto* picture = findChild<QLabel*>("lNoDiscPicture"))
            picture->setPixmap(discPicture(72, devicePixelRatioF()));
        refresh();
    }
}

}  // namespace tuxdsk

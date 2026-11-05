#pragma once

#include <QDialog>

#include "discpane.h"
#include "preferences.h"

class QAction;
class QLabel;
class QToolButton;
namespace tuxape {
class PluginHost;
struct PluginTiles;
}

namespace tuxdsk {

// TuxDSK's window: a disc, or two side by side.
//
// Each disc has its own bar of pictograms (see DiscPane). Between the two,
// a narrow bar of what goes from one to the other: files copied either way,
// the discs swapped, and the discs or two files compared. Along the bottom,
// a line that says what was last done, and the window's own buttons: the
// second disc, shown or not; the settings, in a menu (what a file added is
// taken for, whether a file exported keeps its header, the clean-up of
// headers, files past the 42nd track); and About.
class ManagerWindow : public QDialog {
    Q_OBJECT

public:
    // `host` is TuxAPE, for the discs put in its drives; it may be null, as
    // it is when a test shows the window by itself.
    explicit ManagerWindow(tuxape::PluginHost* host, QWidget* parent = nullptr);

    // The first disc (0) and the second (1).
    DiscPane* pane(int index) const { return panes_[index]; }
    const ManagerOptions& options() const { return options_; }
    bool twoDiscs() const;
    void setTwoDiscs(bool on);

    // The files chosen on a disc, copied to the other; how many were.
    int copySelected(int from);
    void swapDiscs();
    // Compares the files chosen, one on each disc, or else the two discs;
    // what it finds, as it is said.
    QString compare();

    // The tiles selected in TuxAPE's Find Graphics window, put on the first
    // disc as a file whose name is asked for, "SPRITE.SPR" to begin with;
    // a disc is made if there is none. `asker` is the window the question
    // is asked over. False if nothing was put on the disc.
    bool takeTiles(const tuxape::PluginTiles& tiles, QWidget* asker = nullptr);
    // A file another plugin gives, put on the first disc as it is, a disc
    // made if there is none. Unless `replace`, a file of that name on the
    // disc is not replaced without asking. False if it was not put there.
    bool takeFile(const QString& name, const std::vector<uint8_t>& content, bool replace, QWidget* asker = nullptr);

    void setStatus(const QString& text);

protected:
    void closeEvent(QCloseEvent* event) override;
    // Escape closes the window as its title bar does: asking first.
    void reject() override;
    void changeEvent(QEvent* event) override;

private:
    tuxape::PluginHost* host_;
    Preferences preferences_;
    ManagerOptions options_;
    DiscPane* panes_[2] = {};
    QWidget* between_ = nullptr;
    QToolButton* two_ = nullptr;
    QAction* import_[3] = {};
    QAction* exportHeader_ = nullptr;
    QAction* clean_ = nullptr;
    QAction* moreTracks_ = nullptr;
    QToolButton* copyRight_ = nullptr;
    QToolButton* copyLeft_ = nullptr;
    QToolButton* swap_ = nullptr;
    QToolButton* compare_ = nullptr;
    QLabel* status_ = nullptr;

    QToolButton* createSettings();
    void readOptions();
    void updateButtons();
};

}  // namespace tuxdsk

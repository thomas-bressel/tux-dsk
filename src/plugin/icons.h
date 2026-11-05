#pragma once

#include <QIcon>
#include <QPixmap>

class QAbstractButton;
class QAction;
class QWidget;

namespace tuxdsk {

// TuxDSK's pictograms, drawn in code on a grid of 20 as TuxAPE draws its
// own, so that the plugin looks like a part of it and stays sharp at any
// scale. Their outlines are in a colour that stands out from the windows'
// (3 to 1 at least), light look or dark: they are drawn again when the
// look changes.
enum class Icon {
    // The disc.
    NewDisc,
    OpenDisc,
    SaveDisc,
    SaveDiscAs,
    // Its files.
    AddFiles,
    ImportDisc,
    ExportFiles,
    ViewFile,
    Properties,
    Rename,
    Delete,
    // TuxAPE's drives.
    DriveA,
    DriveB,
    Run,
    // How the disc is shown.
    Directory,
    Hexadecimal,
    Sectors,
    // From one disc to the other.
    CopyRight,
    CopyLeft,
    Swap,
    Compare,
    // The window.
    TwoDiscs,
    Settings,
    About,
    // The viewer's modes, and what it saves.
    Listing,
    Source,
    Disassembly,
    Screen,
    SaveText,
    SavePicture,
    SaveWindow,
    // From one sector to the next.
    Previous,
    Next,
};

QIcon icon(Icon id);
// For a button that stays down: the same, and when it is down the
// pictogram on a plate with a tick in its corner, so that the state shows
// by more than a colour.
QIcon toggleIcon(Icon id);
// Gives a button or an action its pictogram, and marks it to be drawn
// again by refreshIcons().
void setIcon(QAbstractButton* button, Icon id, bool toggle = false);
void setIcon(QAction* action, Icon id, bool toggle = false);
// Draws again the pictograms of a window, for the look now in use.
void refreshIcons(QWidget* window);

// TuxDSK's own pictogram, for TuxAPE's control panel and the windows'
// empty pages: a disc with its label, in the colour of the windows' text.
QIcon discIcon();
// The same, large, for a window's page: `size` pixels across, for a screen
// of that many pixels to a point.
QPixmap discPicture(int size, qreal pixelRatio = 1.0);

}  // namespace tuxdsk

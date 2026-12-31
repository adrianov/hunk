// Copyright © 2026 Peter Adrianov
// SPDX-License-Identifier: MIT

#pragma once

#include "DiffDoc.hpp"
#include "DiffFold.hpp"
#include "BinRead.hpp"
#include "MdGrab.hpp"
#include "PicRead.hpp"
#include "DiffPopup.hpp"
#include "DiffRevert.hpp"
#include "GitBlame.hpp"
#include "I18nKey.hpp"
#include "LangDef.hpp"

#include <QAbstractScrollArea>
#include <QElapsedTimer>
#include <QHash>
#include <QImage>
#include <QPixmap>
#include <QRegion>
#include <QSet>
#include <QTimer>
#include <QVector>

class BlamePopup;
class QLabel;
class MdView;
class PicZoom;
class QAction;
class QContextMenuEvent;
class QKeyEvent;
class QMenu;
class QMouseEvent;
class QPainter;

enum class SideStyle { Empty, Plain, Add, Del };

// Side-by-side diff. Both panes stay on screen; long lines wrap inside the pane.
// Drag the line between the panes to give one side more room. Double-click it to split them evenly.
// Drag the right edge of a blame column to change its width. Double-click it to restore the default.
class DiffCanvas : public QAbstractScrollArea {
    Q_OBJECT
public:
    explicit DiffCanvas(QWidget *parent = nullptr);

    void setMessage(const QString &text);
    void setRoot(const QString &root);
    void setRevs(const QString &left, const QString &right);
    void setRevertOn(bool on);
    void setWritten(const QStringList &paths);
    QStringList writtenPaths() const;
    void setDoc(const DiffDoc &doc, const QSet<int> &skip, const QString &anchor = QString(), int anchorOffset = 0);
    void setFile(int file, const FileDiff &next);
    void takeLife(const DiffDoc &doc);
    void dropFile(int file);
    void setSkipped(const QSet<int> &files);
    void setNoteKeys(const QSet<QString> &keys);
    void setSearch(const QString &text);
    void setBlame(const QString &path, const BlameSides &blame);
    void awaitBlame(const QString &path);
    void clearBlame(const QString &path);
    void clearAllBlame();
    void setBlameWidth(int width);
    int blameWidthSet() const { return m_blameUser; }
    void showFile(int file);
    void showRow(int file, int row, bool oldSide);
    int scrollTop() const;
    void setScrollTop(int y);
    // True while the user has driven the pane (wheel, mouse, keys) within the last moment.
    bool interacting() const;
    QString visiblePath(int *bandTop) const;
    int headerHeight() const { return m_headerH; }
    void setRendered(const QString &path, bool on);
    void dropMarkdown();
    bool renderedFile(int file) const;
    bool renderedReady(const QString &path);
    bool hasFile(const QString &path) const;
    void markReviewed(int file) { if (file >= 0) emit reviewRequested(file); }
    bool hasSelection() const { return m_selFile >= 0 && m_selRow >= 0; }
    int selectedFile() const { return m_selFile; }
    int selectedRow() const { return m_selRow; }
    bool selectedOldSide() const { return m_selOld; }
    bool markedRows(int file, int row, bool oldSide, int *from, int *to) const;

signals:
    void commentRequested(int file, int row, bool oldSide);
    void reviewRequested(int file);
    void fileScrolled(int file);
    void layoutChanged();
    void openDefinition(const QString &path, int line, bool prior);
    void revertRequested(int file, const QList<RevertPick> &picks);
    void searchRequested(const QString &text);
    void blameRequested(const QString &path);
    void blameWidthChanged(int width);
    void writtenChanged(const QStringList &paths);

protected:
    void showEvent(QShowEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    bool viewportEvent(QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    struct Band {
        enum Kind { Header, Row, Note, Fold, Pad, Hold };
        Kind kind = Row;
        int file = -1;
        int row = -1;
        int y = 0;
        int h = 0;
        int end = -1;
        bool split = false;
        bool old = false;
    };

    struct TextMark {
        int file = -1;
        int row = -1;
        bool old = false;
        int pos = 0;
        bool code = false;
    };

    void ensureFont();
    void measureGutters();
    int gutterPixels(int maxLine) const;
    int gutterAt(int file) const;
    void prepareWidth();
    int clampSplit(int viewW, int x) const;
    int pairSplit(int viewW) const;
    bool layoutStale() const;
    int sideOrigin(bool single, int x, bool *left) const;
    void dropPieces();
    void holdPaint(bool on);
    void keepUi();
    void colorDoc();
    bool takeWait();
    void applyDoc(const DiffDoc &doc, const QSet<int> &skip);
    void layBands();
    void layShown();
    void ensureFile(int file);
    int holdHigh(const FileDiff &file) const;
    void rebuild();
    void relayoutFile(int fileIndex);
    void keepScroll(int top, int delta);
    int fileBands(int fileIndex, int *end) const;
    void appendTail(const QList<Band> &tail, int delta);
    void publishLayout();
    void applyNotePaths(const QSet<QString> &keys);
    void addFileBands(int fileIndex, int *y);
    void addFileBody(int fileIndex, int *y);
    void holdFile(int fileIndex, int *y);
    void layFileRows(int fileIndex, int *y);
    void addNoteBand(int fileIndex, int high, int *y);
    bool fileLaid(int file) const;
    bool bandNear(const Band &band, int top, int bottom) const;
    int noteHigh(int fileIndex);
    int picSplit(const FileDiff &file, int viewW) const;
    QString picKey(int fileIndex) const;
    QString picNote(int fileIndex);
    QString headerNote(int fileIndex);
    void armPic(int fileIndex);
    bool paintLoaded(QPainter &painter, const Band &band, const FileDiff &file, int viewW);
    int picIndex(const QString &key) const;
    void takePic(const QString &key, const PicSides &pics);
    void armPicZoom();
    void placePicZoom();
    void hidePicZoom();
    int picAt(int x, int y) const;
    int picMenuAt(const QPoint &global) const;
    bool openPicZoom(int file);
    bool pressPic(const Band *band);
    bool picZoomable(int file) const;
    bool hoverPic(const Band *band, int x);
    void hoverNote(const Band *band, int x);
    void hoverLoaded();
    QAction *addPicAction(QMenu *menu, const QPoint &global);
    bool takePicMenu(const QAction *picked, QAction *pic, const QPoint &global);
    void armBin(int fileIndex);
    void takeBin(const QString &key, const BinSides &bins);
    QString binNote(int fileIndex);
    int binHigh(int fileIndex);
    bool paintBin(QPainter &painter, const Band &band, const FileDiff &file, int viewW);
    void addPairBands(int fileIndex, bool single, int *y);
    void addRowBands(int fileIndex, int *y);
    void addLooseBands(int fileIndex, int *y);
    void addLooseSide(int fileIndex, bool old, int *y);
    void addLoosePad(int fileIndex, bool old, int from, int end);
    void addFoldBand(int fileIndex, const FoldSpan &span, int *y);
    void addCodeBand(int fileIndex, int rowIndex, bool single, int *y);
    QSet<int> pinnedRows(int fileIndex) const;
    void keepFileOpen(int file, const FileDiff &next);
    void showHidden(int file, int first, int last);
    void revealRow(int file, int row);
    void ensureRow(int fileIndex, int rowIndex, bool single);
    void wrapRow(DiffRow *row, bool single, int file);
    bool rowReady(int fileIndex, const DiffRow &row) const;
    int guessHigh(const DiffRow &row, bool single, int file) const;
    int guessSide(const DiffRow &row, bool old, int file) const;
    int rowHeight(const DiffRow &row, bool single) const;
    int sideHigh(const DiffRow &row, bool old) const;
    int shownHigh(const Band &band) const;
    bool wrapShown(int scrollY);
    void wrapPaint();
    void updateScroll();
    void updateVertical(int viewH);
    void paintContents(const QRegion &dirty);
    void paintDoc(QPainter &painter, const QRegion &dirty);
    void paintVisible(QPainter &painter, int scrollY, const QRegion &dirty);
    int stickyFile(int scrollY, const QRegion &dirty) const;
    void paintSticky(QPainter &painter, int scrollY, const QRegion &dirty);
    void keepBars();
    void resetBits();
    void paintBits(const QRect &rect);
    void scrollBits();
    void syncBits(const QRegion &dirty);
    bool paintNotice();
    void paintBand(QPainter &painter, const Band &band);
    void paintHeaderBand(QPainter &painter, const Band &band, const FileDiff &file, int viewW);
    void paintNoteBand(QPainter &painter, const Band &band, const FileDiff &file, int viewW);
    void paintRendered(QPainter &painter, const Band &band, const FileDiff &file, int viewW);
    void paintRow(QPainter &painter, const Band &band, const FileDiff &file, int viewW);
    void paintLoose(QPainter &painter, const Band &band, const FileDiff &file, int viewW);
    void paintPad(QPainter &painter, const Band &band, int viewW);
    void paintFold(QPainter &painter, const Band &band, int viewW);
    void paintSingle(QPainter &painter, const Band &band, const FileDiff &file, const DiffRow &row, int viewW);
    void paintPair(QPainter &painter, const Band &band, const FileDiff &file, const DiffRow &row, int viewW);
    void paintSelection(QPainter &painter, const Band &band, int viewW);
    void paneRect(const Band &band, int viewW, int *x, int *w) const;
    void paintOneSide(QPainter &painter, int cellX, int cellW, SideStyle style, RowHeat heat, const QString &text,
                      int number, const QList<Piece> &pieces, bool note, int top, int height, int file, int row,
                      bool oldSide, const QString &path);
    void paintBlame(QPainter &painter, int cellX, int top, int height, int number, int file, const QString &path,
                    bool oldSide);
    void paintNoteBlame(QPainter &painter, const Band &band, const FileDiff &file, int viewW);
    void paintNoteText(QPainter &painter, const Band &band, const FileDiff &file, int viewW);
    int noteInset(const FileDiff &file) const;
    void paintTextMark(QPainter &painter, int cellX, int cellW, int top, int height, int file, int row, bool oldSide,
                       const QString &text, const QList<Piece> &pieces, int margin);
    void paintSearch(QPainter &painter, int cellX, int cellW, int top, int height, const QString &text,
                     const QList<Piece> &pieces, int margin);
    void relayoutBlame();
    void measureBlame();
    int clampBlame(int width) const;
    void applyBlameWidth(const QString &path, bool spanChanged);
    int sideMargin(int file) const;
    int sideMargin(const QString &path) const;
    int blameWidth(const QString &path) const;
    const BlameLine *blameAt(const QString &path, int number, bool oldSide) const;
    bool blameHit(const FileDiff &file, int x, bool *oldSide) const;
    const BlameLine *blameLineAt(const Band *band, int x) const;
    void hoverBlame(const Band *band, int x);
    void armBlameTip();
    void keepBlameTip(const BlameLine &line);
    void showBlameTip();
    void hideBlameTip();
    void dropBlameTip();
    void stopBlameTip();
    void dropTips();
    bool overBlameTip() const;
    BlamePopup *ensureBlamePopup();
    void hoverI18n(int x, int y);
    void paintFileHeader(QPainter &painter, const QRect &rect, const FileDiff &file, int fileIndex, const QFont &font,
                         bool hot);
    QRect titleCheck(const QRect &header) const;
    bool stickyZone(int viewY, int scrollY) const;
    int stuckTitle(int scrollY, QRect *check) const;
    int bandTitle(int viewY, int scrollY, QRect *check) const;
    int titleFile(int viewY, QRect *check) const;
    bool titlePress(int x, int viewY);
    bool hoverTitle(int x, int viewY);
    void takePress(QMouseEvent *mouse);
    void trackHover(QMouseEvent *mouse, int x, int y);
    bool pressIgnored(QMouseEvent *mouse) const;
    bool headerPress(QMouseEvent *mouse) const;
    bool onSplit(const Band *band, int x) const;
    bool grabSplit(const Band *band, int x);
    bool dragSplit(int x, QMouseEvent *mouse);
    void moveSplit(int x);
    void hoverMouse(QMouseEvent *mouse);
    void commitSplit();
    bool releaseSplit(QMouseEvent *mouse);
    bool evenSplit(QMouseEvent *mouse);
    bool blameBand(const Band *band) const;
    int blameBase(const Band *band, int x) const;
    bool onBlameEdge(const Band *band, int x) const;
    bool onEdge(const Band *band, int x) const;
    bool grabBlame(const Band *band, int x);
    bool grabEdge(const Band *band, int x);
    bool dragBlame(int x, QMouseEvent *mouse);
    bool dragEdge(int x, QMouseEvent *mouse);
    void moveBlame(int x);
    void commitBlame();
    bool releaseBlame(QMouseEvent *mouse);
    bool releaseEdge(QMouseEvent *mouse);
    bool evenBlame(QMouseEvent *mouse);
    void chooseRow(const Band &band, int x);
    void hoverRow(const Band *band);
    void hoverCursor(const Band *band, int x);
    void placeCursor();
    bool canFollow(int x, int y) const;
    bool defFollows() const;
    bool openMark(const TextMark &hit);
    void followHand();
    void seek(const QString &name);
    void afterSeek(const QString &name);
    Q_INVOKABLE void indexReady();
    void refreshDef();
    bool seekBusy(const QString &name) const;
    bool awaitSeek();
    bool deferJump(const LangSpot &spot);
    void armHover();
    void wireScrollbar();
    void onScroll();
    void noteInteract();
    QString hoverI18nKey(int file, int row, bool old, int pos) const;
    I18nDef i18nJump(const TextMark &hit) const;
    bool openI18n(const TextMark &hit);
    QString methodName(int file, int row, bool old, int column, int *line, QString *receiver,
                       bool *onDef = nullptr) const;
    QString linkPath(const TextMark &hit) const;
    void hoverDef(int x, int y);
    bool hoverSpot(int x, int y, LangSpot *spot) const;
    void keepDef(const LangSpot &spot);
    void showDef();
    void presentDef(const LangDef &def);
    bool jumpMod(Qt::KeyboardModifiers mods) const;
    void chooseDef(int x, int y);
    bool openSpot(const LangSpot &spot);
    bool openShown(const LangSpot &spot) const;
    LangSpot clickSpot(const TextMark &hit) const;
    void holdJump(const LangSpot &spot);
    void finishJump();
    bool mouseEvent(QEvent *event);
    void clearDef();
    void dropDef();
    void hideDef();
    void stopDef();
    bool overDef() const;
    DefPopup *ensurePopup();
    void foldHit(const Band &band, int x, int *first, int *last) const;
    bool openFold(const Band *band, int x);
    void setHover(int file, int row);
    void onPress(QMouseEvent *mouse);
    void pressAt(QMouseEvent *mouse, int x, int y);
    void onMove(QMouseEvent *mouse);
    void pressRow(const Band &band, int x, int y, QMouseEvent *mouse);
    void clearMark();
    void beginText(int x, int y, bool extend);
    TextMark codeAt(TextMark mark, const DiffRow &row, int localX, int localY) const;
    void takeWord(const TextMark &hit);
    void stretchWord(TextMark *hit);
    bool wordFresh() const;
    bool onWord(const TextMark &hit) const;
    bool lineMarked(const TextMark &hit) const;
    void markLine(const TextMark &hit, int size);
    TextMark clickMark(const QMouseEvent *mouse) const;
    bool takeLine(int x, int y);
    void holdText();
    void dragText(int x, int y);
    void moveDrag(int x, int y);
    void armDrag();
    void scrollDrag();
    void trackDrag(int x, int viewY);
    bool dragHeld();
    int textTop() const;
    int outsideAt(int viewY) const;
    bool rollDrag(int outside);
    void paceDrag(int outside);
    int edgeDoc(int viewY) const;
    int paneX(int x) const;
    void dragEdge(int x, int y, bool upward);
    void endText(QMouseEvent *mouse);
    void selectAll();
    int paneFile() const;
    bool paneOld(int file) const;
    bool sideEnd(int file, bool old, int *first, int *last, int *end) const;
    bool fullMark(const TextMark &from, const TextMark &to) const;
    void dropDrag();
    void showMark(int file, bool old, int first, int last, int end);
    bool paneKey(const QKeyEvent *key);
    bool paneFocus() const;
    bool selectPress(const QKeyEvent *key);
    bool movePress(const QKeyEvent *key);
    bool placeCaret();
    void viewEdge(int *top, int *bottom) const;
    bool rowShown(int file, int row) const;
    bool shownBand(const Band &band, int file, bool old, int top, int bottom) const;
    int shownRow(int file, bool old, int first, int last) const;
    int caretRow(int file, bool old, int first, int last) const;
    void seedCaret(int file, bool old, int row);
    bool collapseMove(bool forward);
    void moveCaret(int kind, bool extend);
    void applyMove(int kind);
    void stepChar(int dir);
    void stepWord(int dir);
    void stepLine(int dir);
    void stepEdge(bool end);
    void stepDoc(bool end);
    int nearRow(int row, int dir) const;
    QString caretLine() const;
    void followCaret();
    void scrollCaret();
    const Band *caretBand() const;
    void scrollBand(const Band &band);
    void pickWord(QMouseEvent *mouse);
    TextMark textAt(int x, int y) const;
    bool markEnds(TextMark *from, TextMark *to) const;
    bool markSpan(int file, int row, bool oldSide, int size, int *start, int *end) const;
    QString markedText() const;
    QString markedDiff() const;
    void copyMarked();
    void copyDiff();
    bool copyPress(const QKeyEvent *key);
    const Band *menuBand(const QPoint &global) const;
    QList<RevertPick> revertAsk(const QPoint &global, int *file) const;
    QAction *prepareRevert(QMenu *menu, const QPoint &global, int *file, QList<RevertPick> *picks);
    QAction *addTextSearch(QMenu *menu, QString *query);
    bool reviewAsk(const QPoint &global, int *file, int *row, bool *oldSide) const;
    QAction *addReviewAction(QMenu *menu, const QPoint &global);
    QString menuPath(const QPoint &global) const;
    QAction *addBlameAction(QMenu *menu, const QString &path);
    QAction *addAlignAction(QMenu *menu, const QString &path);
    bool takeAlign(const QAction *picked, QAction *align, const QString &path);
    bool takeReview(const QAction *picked, QAction *review, const QPoint &global);
    void toggleWritten(const QString &path);
    bool fileWritten(int fileIndex) const;
    void takePane(const QAction *picked, QAction *copy, QAction *diff, QAction *find, const QString &query,
                  QAction *revert, int file, const QList<RevertPick> &picks);
    void runPaneMenu(QMenu *menu, QAction *copy, QAction *diff, const QPoint &global);
    void clearHover();
    const Band *bandAt(int y) const;
    const Band *paneBand(int x, int y) const;
    bool bandHere(const Band &band, int file, int row, bool old) const;
    bool inGutter(int file, int x, bool *oldSide) const;
    int pointFile() const;
    void emitVisibleFile();
    void scrollToAnchor(const QString &path, int offset, int fallback = -1);
    int fileAt(int y) const;
    int renderedHigh(int file);
    QString mdKey(int file) const;
    void armWrap();
    void armMarkdown();
    void armMdViews();
    void attachMdViews();
    void hideMdViews();
    const Band *liveMd() const;
    const Band *readyMd();
    void showLiveMd(const Band &band);
    void placeMdSide(MdView *view, const QRect &box, const QString &key, const MdSide &side, const QString &dir, int pageY);
    void showOneMd(const FileDiff &file, const ReadText &text, const QString &key, int clipTop, int high, int viewW,
                   int pageY);
    void showPairMd(const ReadText &text, const QString &key, int clipTop, int high, int split, int viewW, int pageY);
    void coverMd(const QRect &box, const QPixmap &under, int pending);
    void curtainMd(const QRect &band, int pending);
    void mdRevealed();
    void placeMdViews();
    bool mdWheel(QObject *watched, QEvent *event);
    bool needMd(int file, const QString &key) const;
    void armMd(int file);
    QPixmap mdBitsSlice(const QRect &band);
    void takeMd(const QString &key, const MdShot &shot);
    void shiftDropped(int file);
    bool headerStuck(int scrollY) const;
    int nextHeaderY(int file) const;
    int stickyTop(int scrollY) const;
    int modeAt(const QRect &header, int x, int y) const;
    int modesWidth(const QFont &font) const;
    QRect modeRect(const QRect &header, const QFont &font, bool rendered) const;
    void paintHeaderModes(QPainter &painter, const QRect &rect, const QFont &font, const FileDiff &file, bool on) const;
    int paintTrail(QPainter &painter, const QRect &rect, const QFont &font, const FileDiff &file, const QString &note,
                   int baseline, bool rendered) const;
    QRect titleHeader(int viewY, const QRect &check) const;
    bool pressMode(int file, const QRect &header, int x, int viewY);
    void showTitleTip(int file, bool onCheck, int mode);

    DiffDoc m_doc;
    QString m_root;
    QString m_leftRev;
    QString m_rightRev;
    QHash<QString, PicSides> m_picBy;
    QSet<QString> m_picWait;
    QHash<QString, BinSides> m_binBy;
    QSet<QString> m_binWait;
    PicZoom *m_picZoom = nullptr;
    int m_picFull = -1;
    bool m_revertOn = false;
    QSet<QString> m_written;
    QString m_message;
    QString m_search;
    QList<Band> m_bands;
    QSet<QString> m_notes;
    QSet<int> m_skip;
    QSet<QString> m_rendered;
    QHash<QString, MdShot> m_mdBy;
    QHash<QString, ReadText> m_mdTextBy;
    QSet<QString> m_mdWait;
    MdGrab *m_mdGrab = nullptr;
    MdView *m_mdLeft = nullptr;
    MdView *m_mdRight = nullptr;
    QLabel *m_mdCurtain = nullptr;
    QTimer m_mdSettle;
    QElapsedTimer m_mdScroll;
    int m_mdReveal = 0;
    bool m_mdAttached = false;
    QVector<QSet<int>> m_open;
    QVector<int> m_wrapW;
    QVector<int> m_gutterOf;
    QVector<char> m_laid;
    QFont m_mono;
    int m_rowH = 20;
    int m_headerH = 48;
    int m_digitW = 8;
    int m_gutterW = 56;
    QFont m_blameFont;
    int m_blameDateW = 0;
    int m_blameW = 0;
    int m_blameUser = 0;
    int m_blameLaid = -1;
    bool m_dragBlame = false;
    int m_blameDx = 0;
    int m_blameBase = 0;
    QHash<QString, BlameSides> m_blame;
    QHash<QString, int> m_blameDateOf;
    QSet<QString> m_blameWait;
    int m_docH = 0;
    int m_viewW = -1;
    QImage m_bits;
    int m_bitsY = -1;
    double m_split = 0.5;
    int m_splitW = -1;
    bool m_dragSplit = false;
    bool m_sizing = false;
    int m_splitDx = 0;
    QTimer m_wrapTimer;
    QElapsedTimer m_uiClock;
    QElapsedTimer m_busyClock;
    bool m_laying = false;
    bool m_layAgain = false;
    bool m_docWait = false;
    int m_paintHold = 0;
    DiffDoc m_waitDoc;
    QSet<int> m_waitSkip;
    QString m_waitAnchor;
    int m_waitOffset = 0;
    int m_selFile = -1;
    int m_selRow = -1;
    bool m_selOld = false;
    TextMark m_anchor;
    TextMark m_caret;
    int m_goal = -1;
    qint64 m_wordMs = 0;
    int m_wordFrom = 0;
    int m_wordTo = 0;
    bool m_dragText = false;
    QTimer m_dragTimer;
    int m_hoverFile = -1;
    int m_hoverRow = -1;
    QTimer m_defTimer;
    QTimer m_defHide;
    LangSpot m_defSpot;
    LangDef m_defHit;
    QSet<QString> m_seeking;
    bool m_defWait = false;
    QString m_link;
    LangSpot m_jumpSpot;
    QWidget *m_defPopup = nullptr;
    QTimer m_blameTimer;
    QTimer m_blameHide;
    BlameLine m_blameLine;
    QWidget *m_blamePopup = nullptr;
    int m_checkFile = -1;
    bool m_headTip = false;
    int m_lastFile = -1;
};

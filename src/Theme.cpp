#include "Theme.h"

QString appStyleSheet()
{
    return QStringLiteral(R"QSS(
* {
    font-family: "Microsoft YaHei UI", "Segoe UI", "PingFang SC", "Noto Sans CJK SC";
    color: #1e2130;
    outline: none;
}
QWidget#Root { background: #f4f5fb; }
QWidget#AuthRoot {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #17182f, stop:0.42 #2e2778, stop:0.78 #5a45d4, stop:1 #8f73f5);
}
QFrame#TitleBar { background: #fbfbfe; border: none; }
QLabel#TitleName { font-size: 13px; font-weight: 700; color: #24263a; }
QLabel#TitlePill { background: #efedff; color: #5b4bd6; border-radius: 8px; padding: 2px 8px; font-size: 10px; font-weight: 600; }
QPushButton#TitleMin, QPushButton#TitleMax, QPushButton#TitleClose {
    background: transparent; border: none; border-radius: 8px; font-size: 14px; color: #5a6070;
    min-width: 34px; min-height: 28px; max-width: 34px; max-height: 28px;
}
QPushButton#TitleMin:hover, QPushButton#TitleMax:hover { background: #eeeff7; }
QPushButton#TitleClose:hover { background: #e5484d; color: white; }

QFrame#SideBar { background: #fbfbfe; border-right: 1px solid #e9eaf2; }
QLabel#SideBrand { font-size: 18px; font-weight: 700; color: #1d1f33; }
QLabel#SideBrandSmall { font-size: 9px; font-weight: 700; color: #9a98b8; letter-spacing: 1px; }
QPushButton#NavBtn {
    text-align: left; padding: 10px 12px; border: none; border-radius: 11px;
    color: #555b6e; font-size: 13px; font-weight: 500; background: transparent;
}
QPushButton#NavBtn:hover { background: #f0effc; color: #4a3dc7; }
QPushButton#NavBtn:checked {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #6c5ce7, stop:1 #8b78ff);
    color: white; font-weight: 600;
}
QFrame#UserChip { background: #f4f3ff; border: 1px solid #e7e4fb; border-radius: 12px; }
QLabel#Avatar {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #6c5ce7, stop:1 #a18cff);
    color: white; border-radius: 16px; font-weight: 700; font-size: 13px;
}
QLabel#UserName { font-size: 12px; font-weight: 600; color: #2c2f42; }
QLabel#UserRole { font-size: 10px; color: #8a8fa3; }

QLabel#PageTitle { font-size: 21px; font-weight: 700; color: #1c1e2f; }
QLabel#PageSub { font-size: 12px; color: #868da0; }
QLabel#ProviderChip {
    background: #efedff; color: #5b4bd6; border: 1px solid #ded9ff; border-radius: 12px;
    padding: 4px 10px; font-size: 11px;
}
QScrollArea#PageScroll { border: none; background: transparent; }
QScrollArea#PageScroll > QWidget > QWidget { background: transparent; }
QScrollBar:vertical { background: transparent; width: 8px; margin: 2px; }
QScrollBar::handle:vertical { background: #d7d8e4; border-radius: 4px; min-height: 30px; }
QScrollBar::handle:vertical:hover { background: #b9b9d0; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }
QScrollBar:horizontal { background: transparent; height: 7px; margin: 2px; }
QScrollBar::handle:horizontal { background: #d7d8e4; border-radius: 3px; min-width: 30px; }
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0px; }

QFrame#Card { background: #ffffff; border: 1px solid #e9eaf2; border-radius: 16px; }
QFrame#CardSoft { background: #fbfbff; border: 1px solid #ececf7; border-radius: 14px; }
QFrame#HeroCard {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #251f66, stop:0.5 #5945d2, stop:1 #9075ff);
    border: none; border-radius: 20px;
}
QLabel#HeroHello { color: #d9d3ff; font-size: 12px; font-weight: 600; }
QLabel#HeroTitle { color: white; font-size: 27px; font-weight: 700; }
QLabel#HeroSub { color: #dedaff; font-size: 12px; }
QLabel#HeroBig { color: rgba(255,255,255,0.13); font-size: 92px; font-weight: 800; }
QPushButton#HeroBtnWhite {
    background: white; color: #4f3fd0; border: none; border-radius: 17px;
    padding: 8px 17px; font-weight: 700; font-size: 12px;
}
QPushButton#HeroBtnWhite:hover { background: #f1eeff; }
QPushButton#HeroBtnOutline {
    background: rgba(255,255,255,0.10); color: white; border: 1px solid rgba(255,255,255,0.42);
    border-radius: 17px; padding: 8px 17px; font-size: 12px; font-weight: 600;
}
QPushButton#HeroBtnOutline:hover { background: rgba(255,255,255,0.20); }

QFrame#ToolCard { background: #ffffff; border: 1px solid #e9eaf2; border-radius: 16px; }
QLabel#ToolIcon { font-size: 25px; background: #f2f0ff; border-radius: 14px; }
QLabel#CardTitle { font-size: 15px; font-weight: 700; color: #1e2130; }
QLabel#CardDesc { font-size: 12px; color: #7c8394; }
QLabel#FieldLabel { font-size: 12px; font-weight: 600; color: #444a5c; }
QLabel#Hint { font-size: 11px; color: #8b91a3; }
QLabel#MutedText { font-size: 12px; color: #858b9d; }
QLabel#ErrorText {
    font-size: 12px; color: #d63c41; background: #fff2f2; border: 1px solid #ffdada;
    border-radius: 9px; padding: 7px 10px;
}
QLabel#SuccessText {
    font-size: 12px; color: #0e9f6e; background: #effbf5; border: 1px solid #c9f2df;
    border-radius: 9px; padding: 7px 10px;
}
QLabel#InfoText { font-size: 12px; color: #5646c9; }
QFrame#InfoBanner { background: #f3f1ff; border: 1px solid #e2ddff; border-radius: 12px; }
QFrame#WarnBanner { background: #fff8e8; border: 1px solid #ffe7b3; border-radius: 12px; }
QLabel#WarnText { font-size: 12px; color: #8a5a00; }
QLabel#StatValue { font-size: 18px; font-weight: 700; color: #1e2130; }
QLabel#StatLabel { font-size: 11px; color: #8a90a0; }
QFrame#StatBox { background: #f8f8fd; border: 1px solid #ececf5; border-radius: 12px; }
QLabel#PaletteTitle { font-size: 13px; font-weight: 700; color: #2a2d40; }
QLabel#SkinName { font-size: 20px; font-weight: 700; color: #1f2136; }
QLabel#SkinDesc { font-size: 12px; color: #7c8394; }
QLabel#PreviewCanvas { background: #f6f4ff; border: 1px solid #e7e3fb; border-radius: 16px; }
QLabel#RawCanvas { background: #f8f8fd; border: 1px solid #ececf5; border-radius: 12px; }
QFrame#PaletteSwatch { border-radius: 6px; border: 1px solid rgba(0,0,0,0.08); }

QPushButton#CardLink {
    background: transparent; border: none; color: #5b4bd6; font-weight: 600;
    font-size: 12px; text-align: left; padding: 0px;
}
QPushButton#CardLink:hover { color: #3f2fc0; }
QPushButton#LinkBtn {
    background: transparent; border: none; color: #5b4bd6; font-size: 12px;
    font-weight: 600; padding: 2px;
}
QPushButton#LinkBtn:hover { color: #3a2bc0; }
QPushButton#ChipBtn {
    background: #f4f3ff; border: 1px solid #e4e0ff; color: #5b4bd6;
    border-radius: 13px; padding: 5px 11px; font-size: 11px;
}
QPushButton#ChipBtn:hover { background: #e9e6ff; }
QPushButton#SecondaryBtn {
    background: #f5f5fb; border: 1px solid #e2e3ee; border-radius: 16px;
    padding: 8px 14px; color: #4b5162; font-size: 12px; font-weight: 600;
}
QPushButton#SecondaryBtn:hover { background: #eeeefe; border-color: #cfc9ff; }
QPushButton#SecondaryBtn:disabled { color: #b3b6c4; background: #f7f7fb; }
QPushButton#StopBtn {
    background: #fff2f2; border: 1px solid #ffd7d7; border-radius: 16px;
    padding: 8px 14px; color: #d63c41; font-size: 12px; font-weight: 600;
}
QPushButton#StopBtn:hover { background: #ffe7e7; }
QPushButton#StopBtn:disabled { color: #c9b3b3; background: #fbf7f7; }
QPushButton#MiniBtn {
    background: #f5f5fb; border: 1px solid #e2e3ee; border-radius: 8px;
    padding: 4px 9px; color: #555b6e; font-size: 11px;
}
QPushButton#MiniBtn:hover { background: #eeeefe; }

QFrame#Segmented { background: #f1f0fb; border-radius: 12px; }
QPushButton#SegTab {
    background: transparent; border: none; border-radius: 9px; padding: 8px 0;
    color: #6e7488; font-weight: 600; font-size: 13px;
}
QPushButton#SegTab:hover { color: #4f3fd0; }
QPushButton#SegTab:checked { background: white; color: #4f3fd0; }

QFrame#AuthCard { background: #ffffff; border: 1px solid rgba(255,255,255,0.55); border-radius: 22px; }
QLabel#AuthBrand { color: white; font-size: 22px; font-weight: 700; }
QLabel#AuthHeadline { color: white; font-size: 40px; font-weight: 700; }
QLabel#AuthTagline { color: #ded9ff; font-size: 14px; }
QLabel#AuthFeature {
    color: #f0edff; font-size: 13px; background: rgba(255,255,255,0.10);
    border: 1px solid rgba(255,255,255,0.18); border-radius: 14px; padding: 7px 13px;
}
QLabel#AuthFooter { color: rgba(255,255,255,0.55); font-size: 11px; }
QLabel#AuthTitle { font-size: 22px; font-weight: 700; color: #1e2130; }
QLabel#AuthSub { font-size: 12px; color: #858b9d; }
QLabel#AuthSideTitle { color: #ffffff; font-size: 17px; font-weight: 700; }
QLabel#AuthSideText { color: #d8d4f7; font-size: 12px; }

QLineEdit, QTextEdit, QPlainTextEdit {
    background: #f9f9fd; border: 1px solid #e4e6f0; border-radius: 10px;
    padding: 8px 11px; font-size: 13px; selection-background-color: #6c5ce7; selection-color: white;
}
QLineEdit { min-height: 20px; }
QLineEdit:focus, QTextEdit:focus, QPlainTextEdit:focus { border: 1px solid #8b78ff; background: #ffffff; }
QLineEdit:disabled, QTextEdit:disabled { color: #a8acb9; background: #f3f3f8; }
QTextEdit#PromptEdit { font-size: 13px; }
QComboBox {
    background: #f9f9fd; border: 1px solid #e4e6f0; border-radius: 10px;
    padding: 7px 10px; font-size: 13px; min-height: 20px;
}
QComboBox:hover { border-color: #c9c2ff; }
QComboBox::drop-down { border: none; width: 24px; }
QComboBox::down-arrow { image: none; width: 0px; }
QComboBox QAbstractItemView {
    background: white; border: 1px solid #e4e6f0; border-radius: 8px;
    selection-background-color: #efedff; selection-color: #3c2fbf; outline: 0; padding: 4px;
}
QCheckBox { font-size: 12px; color: #4b5162; spacing: 6px; }
QListWidget {
    background: #fbfbff; border: 1px solid #e9eaf2; border-radius: 11px;
    padding: 4px; font-size: 12px;
}
QListWidget::item { padding: 5px 6px; border-radius: 7px; color: #3b4052; }
QListWidget::item:selected { background: #efedff; color: #3c2fbf; }
QListWidget::item:hover { background: #f5f4ff; }
QListWidget#SkinGallery { background: transparent; border: none; padding: 0px; }
QListWidget#SkinGallery::item { border-radius: 10px; padding: 4px; }
QListWidget#BugFiles::item { padding: 4px 6px; }
QTextBrowser#ReportView {
    background: #fbfbff; border: 1px solid #e9eaf2; border-radius: 12px;
    padding: 12px; font-size: 13px; color: #2b2f40;
}
QTextBrowser#ReportView a { color: #5b4bd6; }
QPlainTextEdit#LogView {
    background: #fbfbff; border: 1px solid #e9eaf2; border-radius: 12px;
    padding: 10px; font-family: "Cascadia Mono", "Consolas", monospace; font-size: 12px; color: #3b4052;
}
QLabel#BigEmoji { font-size: 42px; }
QToolTip { background: #24263a; color: white; border: none; padding: 5px 8px; }
)QSS");
}

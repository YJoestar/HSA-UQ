#pragma once

#include <QColor>
#include <QString>

namespace hsa::gui {

enum class ThemeMode {
    Light,
    Dark,
};

// Semantic colour roles used by the whole presentation layer.
//
// The short "legacy" names at the top are retained because charts, tables and
// a few widgets were written against them. They are aliases of the semantic
// roles below rather than independent colours.
struct Palette {
    // Compatibility aliases (do not introduce new uses).
    QColor ink;
    QColor muted;
    QColor line;
    QColor paper;
    QColor wash;
    QColor navy;
    QColor navyDark;
    QColor teal;
    QColor amber;
    QColor red;
    QColor green;
    QColor softBlue;

    // Surfaces and structure.
    QColor windowBackground;
    QColor surface;
    QColor surfaceSecondary;
    QColor surfaceTertiary;
    QColor surfaceElevated;
    QColor surfaceSunken;
    QColor border;
    QColor borderStrong;
    QColor borderControl;
    QColor divider;

    // Text.
    QColor textPrimary;
    QColor textSecondary;
    QColor textMuted;
    QColor textDisabled;
    QColor textInverse;

    // Actions and selection.
    QColor primary;
    QColor primaryHover;
    QColor primaryPressed;
    QColor primarySubtle;
    QColor onPrimary;
    // Accent reserved for text and boundaries drawn on top of a surface.
    // Separate from `primary` because a button fill that supports white text
    // cannot also be light enough to read as a link on a dark surface.
    QColor actionText;
    QColor selection;
    QColor selectionText;
    QColor focusRing;

    // Brand and semantic status.
    QColor accentTeal;
    QColor accentAmber;
    QColor hotSpot;
    QColor success;
    QColor successText;
    QColor successSubtle;
    QColor warning;
    QColor warningText;
    QColor warningSubtle;
    QColor error;
    QColor errorText;
    QColor errorSubtle;
    QColor info;
    QColor infoText;
    QColor infoSubtle;
    QColor pending;
    QColor pendingText;
    QColor pendingSubtle;
    QColor synthetic;
    QColor syntheticText;
    QColor syntheticSubtle;
    QColor verified;
    QColor verifiedText;
    QColor verifiedSubtle;
    QColor notValidated;
    QColor notValidatedText;
    QColor notValidatedSubtle;

    // Chrome.
    QColor toolbarBackground;
    QColor toolbarBorder;
    QColor sidebarBackground;
    QColor sidebarBorder;
    QColor sidebarText;
    QColor sidebarMuted;
    QColor sidebarHover;
    QColor sidebarActive;
    QColor sidebarActiveText;
    QColor statusBackground;
    QColor statusText;
    QColor menuBarBackground;
    QColor menuBackground;
    QColor menuSelection;
    QColor tooltipBackground;
    QColor tooltipText;

    // Data visualisation.
    QColor chartBackground;
    QColor chartGrid;
    QColor chartAxis;
    QColor chartText;
    QColor chartSeries1;
    QColor chartSeries2;
    QColor chartSeries3;
    QColor chartSeries4;
    QColor chartSeriesMuted;
    QColor legendBackground;
    QColor legendBorder;
};

// Centralised geometry and typography. Point sizes are deliberately expressed
// in Qt points so Windows DPI scaling remains correct at 100/125/150 %.
struct ThemeMetrics {
    qreal bodyPt{11.0};
    qreal densePt{10.0};
    qreal secondaryPt{10.5};
    qreal pageTitlePt{24.0};
    qreal sectionTitlePt{15.0};
    qreal metricValuePt{22.0};
    qreal metricLabelPt{10.0};
    qreal badgePt{8.5};
    qreal navPt{10.0};
    qreal navGroupPt{8.5};

    int pageMarginX{30};
    int pageMarginTop{24};
    int pageMarginBottom{32};
    int sectionGap{16};
    int cardGap{12};
    int cardPadding{16};
    int controlHeight{32};
    int navItemHeight{38};
    int toolbarHeight{56};
    int sidebarWidth{256};
    int sidebarCollapsedWidth{76};
    int radiusSmall{4};
    int radiusMedium{6};
    int radiusLarge{10};
};

[[nodiscard]] const ThemeMetrics& metrics();
[[nodiscard]] int space(int units);

[[nodiscard]] Palette makeLightPalette();
[[nodiscard]] Palette makeDarkPalette();
[[nodiscard]] QString themeDisplayName(ThemeMode mode);
[[nodiscard]] QString themeSettingsValue(ThemeMode mode);

// Builds the complete application style sheet from semantic tokens. All
// colours, point sizes, radii and popup assets flow through this function so
// that no screen needs to hardcode presentation values.
[[nodiscard]] QString buildComponentStyleSheet(const Palette& palette,
                                               const ThemeMetrics& metrics,
                                               ThemeMode mode);

} // namespace hsa::gui

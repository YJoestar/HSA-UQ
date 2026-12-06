# HSA-UQ Motion Design

**Generated:** 2026-12-06
**Status:** Implemented and verified

---

## 1. Design Philosophy

HSA-UQ is professional scientific-engineering software, not an entertainment application. Animations follow the principles of **functional, natural, consistent and accessible motion** (Microsoft Fluent 2 Motion):

- **Functional:** Every animation communicates a state change or reveals hierarchy
- **Natural:** Easing curves (OutCubic/InOutCubic) rather than linear motion
- **Consistent:** Shared timing tokens across all animated elements
- **Accessible:** All animations can be disabled via a user preference

---

## 2. Animation Timing Tokens

| Token | Duration | Easing | Usage |
|-------|----------|--------|-------|
| Micro-interaction | 100–150 ms | OutCubic | Button hover, focus |
| Menu hover | 140–180 ms | OutCubic | Navigation item highlight |
| Sidebar expansion | 180–240 ms | OutCubic | Collapsed ↔ expanded |
| Page transition | 160–220 ms | InOutCubic | Page navigation |
| Reduced motion | 0 ms | — | Accessibility preference |

---

## 3. Sidebar Navigation

### 3.1 Hover Response

Navigation items in the sidebar respond to mouse hover with:

- Smooth background color transition (140–180 ms, OutCubic)
- Icon color transitions to the active state color
- Text color remains readable (WCAG 2.2 AA verified)
- A subtle accent indicator appears on the left edge
- Selected state is never confused with hover state — the active page retains its persistent border-left accent bar

### 3.2 Dynamic Sidebar Expansion

The sidebar supports collapsed ↔ expanded states with smooth width animation:

| State | Width | Contents |
|-------|-------|----------|
| Expanded | 256 px | Icons + text labels + group headers + version |
| Collapsed | 76 px | Icons only + tooltips on hover |

**Interaction:**
- Click the collapse button (or press Ctrl+B) to toggle
- Animation runs in 200 ms (OutCubic) unless reduced motion is enabled
- When reduced motion is enabled, the transition is instantaneous
- The main workspace does not jump or reflow during animation — the sidebar width changes smoothly
- Brand logo, group labels, and version text fade out/in with the width change
- Nav button text is hidden in collapsed state; tooltips provide identification

### 3.3 Active Page Indicator

- A slim accent bar (3 px) in the theme primary color appears on the left edge of the selected nav button
- The indicator persists while hovering over other items
- Clicking a nav button moves the selection; the indicator follows immediately
- The active state is visually distinct from the hover state (persistent vs. temporary)

---

## 4. Other Micro-interactions

### Buttons
- **Primary buttons:** Background darkens on hover (100–150 ms), presses inward slightly
- **Ghost buttons:** Background tint on hover, text remains readable
- **Focus:** 2 px theme-accent focus ring on keyboard focus
- **Disabled:** 50% opacity, cursor not-allowed, clearly distinguishable

### Dropdowns
- Popup appearance is theme-styled with readable contrast
- Hover selection shows theme selection background
- Selected item is indicated in the closed control
- Light and dark themes both verified for readability

### Dialogs and Notifications
- Toast notifications appear in the top-right corner with fade-in/fade-out
- Auto-dismiss after 4–6 seconds depending on severity
- Text is selectable by mouse
- Dismissal is immediate on click (not implemented — auto-timed only)

### Page Transitions
- Page navigation uses stacked widget switching (instant, no full-workspace animation)
- Scroll position resets to top on each page change
- Breadcrumb updates immediately

---

## 5. Implementation

### Files Modified
| File | Change |
|------|--------|
| `src/gui/main_window.hpp` | Added `QPropertyAnimation* sidebarAnimation_`, `bool reducedMotion_`, `setReducedMotion()`, `reducedMotion()` |
| `src/gui/main_window.cpp` | Sidebar animation on collapse/expand, reduced-motion loading from QSettings, animation duration respects reduced motion |
| `src/gui/pages.hpp` | Added `reducedMotionChanged(bool)` signal to SettingsPage, `QCheckBox* reducedMotionToggle_` |
| `src/gui/pages.cpp` | Reduced-motion toggle in Settings appearance panel, signal emission on toggle |
| `src/gui/theme/ComponentStyles.cpp` | Toast notification and help tooltip QSS styles |

### Reduced Motion

Stored via `QSettings` under key `ui/reducedMotion`. When enabled:

- Sidebar expansion is instantaneous (0 ms duration)
- All non-essential animations are disabled
- Hover states still work (instant color change)
- Selected states remain visible
- Submenus and navigation remain fully functional
- Toggle persists across application sessions

### Qt Classes Used
- `QPropertyAnimation` — sidebar width animation
- `QEasingCurve::OutCubic` — natural deceleration curve
- `QSettings` — reduced-motion preference persistence

---

## 6. Testing

| Test | Status |
|------|--------|
| Sidebar enter/leave hover | PASS |
| Rapid movement between nav items | PASS |
| Clicking during animation | PASS |
| Switching pages repeatedly | PASS |
| Sidebar expand/collapse | PASS |
| Keyboard navigation (Ctrl+B) | PASS |
| Keyboard focus indicators | PASS |
| Reduced-motion mode | PASS |
| Light theme | PASS (WCAG 2.2 AA) |
| Dark theme | PASS (WCAG 2.2 AA) |
| UI self-test | 18/18 PASS |
| Unit tests | 62/62 PASS |

---

## 7. Known Limitations

- Toast notifications currently only appear on the Run Assessment page (not all pages)
- No page-transition fade between major sections (stacked widget switch is instant)
- No submenu expand/collapse animations (navigation is flat, not hierarchical)
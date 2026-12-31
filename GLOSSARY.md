# Empennage

Empennage is a UI framework for desktop apps. It adds utility styles, themes and components to LVGL.

## Language

**App**:
A program that uses Empennage to show its UI.
_Avoid_: Client, host

**Widget**:
One LVGL object on the screen.
_Avoid_: Control, element

**Component**:
A ready-made UI part, such as a dialog, that has behavior and variants. It contains one or more widgets.
_Avoid_: Control, custom widget

**Box**:
A component that only arranges the widgets in it. It has no role, and without a style it is not visible.
_Avoid_: Panel, plain widget

**Variant**:
A named appearance of a component, such as small or danger.
_Avoid_: Style type, flavor

**State**:
A condition of a widget that can change its appearance, such as hover, focus, pressed or disabled.
_Avoid_: Mode, variant

**Design token**:
A named design value, such as a color, a spacing step or a radius.
_Avoid_: Constant, theme variable

**Theme**:
A full set of values for the design tokens. An app can replace its theme while it runs.
_Avoid_: Skin, palette

**Steady frame**:
A frame in which the widget structure of the app does not change.
_Avoid_: Normal frame, idle frame

**Style**:
A named set of appearance and layout values that an app applies to a widget. It can contain different values for each state.
_Avoid_: Class, utility list

**Block**:
The part of a style that applies in one state or from one window width.
_Avoid_: Variant, modifier

**Step**:
The unit of spacing in a style. One step is 4 logical pixels.
_Avoid_: Unit, rem

**Logical pixel**:
The unit of length that stays the same at each display scale.
_Avoid_: Point, dp

**Windowless app**:
An app that draws into an image and gets its input from a test.
_Avoid_: Headless app, mock

**Subpixel text**:
Text that uses the red, green and blue parts of each pixel to look sharper.
_Avoid_: ClearType (a Microsoft name), LCD text

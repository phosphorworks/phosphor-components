// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// A model-driven file picker for open, save and folder modes. The host supplies places,
// breadcrumbs, entries and filters, and handles user actions through signals.
//
// `mode` is "open", "save" or "folder". In "open" mode, `multiple` lets the user select more
// than one file and puts the count in the primary button ("Open N"). In "save" mode, a name that
// matches an existing file (via `fileExists` or a non-directory item in `entries`) turns the
// primary button into "Replace". In "folder" mode, files are dim and cannot be selected, and the
// primary button says "Select".
//
// Each entry of `entries` is `{ name, path, isDir, isImage, thumbnail, size, modified, selectable,
// icon }`. An entry with `selectable: false` renders dim and cannot be chosen. A folder whose
// files are mostly pictures automatically uses a 4-column thumbnail grid while `viewMode` is
// "auto". The toolbar button switches between "list" and "grid".
//
// User actions update `searchQuery`, `fileName`, `selectedPaths`, `activeFilterIndex` and
// `viewMode` directly. Set them as values, not as bindings, because a change in the picker
// removes a binding.
//
//   FilePicker {
//       mode: "open"
//       places: [{ heading: true, text: qsTr("Places") }, { id: "home", text: qsTr("Home"), icon: "home", path: "/home/user" }]
//       breadcrumbs: [{ name: "Home", path: "/home/user" }]
//       entries: [{ name: "notes.txt", path: "/home/user/notes.txt", isDir: false, selectable: true }]
//       onFileSelected: paths => openFiles(paths)
//       onCancelled: close()
//   }
Rectangle {
    id: root

    // "open", "save" or "folder".
    property string mode: "open"
    property string title: ""
    property bool multiple: false
    property string currentPath: ""
    property var places: []
    property var breadcrumbs: []
    property var entries: []
    property var filters: []
    property int activeFilterIndex: 0
    property string searchQuery: ""
    property string fileName: ""
    property bool fileExists: false
    // "auto", "list" or "grid".
    property string viewMode: "auto"
    property list<string> selectedPaths: []
    property bool canCreateFolder: mode !== "open"

    readonly property string effectiveViewMode: (viewMode === "list" || viewMode === "grid") ? viewMode : (_isImageFolder ? "grid" : "list")

    signal navigateRequested(string path)
    signal fileSelected(list<string> paths)
    signal saveRequested(string fileName, bool replace)
    signal folderSelected(string path)
    signal newFolderRequested(string name)
    signal filterChanged(int index)
    signal searchChanged(string query)
    signal cancelled

    readonly property real _sidebarWidth: 196
    readonly property real _searchWidth: 196
    readonly property real _filterWidth: 190
    readonly property real _crumbMaxWidth: 200
    readonly property int _gridColumns: 4

    readonly property bool _saving: mode === "save"
    readonly property bool _folderMode: mode === "folder"
    readonly property string _effectiveTitle: {
        if (title !== "")
            return title;
        if (_saving)
            return qsTr("Save file");
        if (_folderMode)
            return qsTr("Select folder");
        return multiple ? qsTr("Open files") : qsTr("Open file");
    }

    readonly property var _crumbList: _isArray(breadcrumbs) ? breadcrumbs : []
    readonly property string _currentPath: {
        if (currentPath !== "")
            return currentPath;
        if (_crumbList.length > 0)
            return _crumbPath(_crumbList[_crumbList.length - 1]);
        return "";
    }
    readonly property string _currentFolderName: _crumbList.length > 0 ? _crumbName(_crumbList[_crumbList.length - 1]) : ""

    readonly property string _needle: searchQuery.trim().toLowerCase()
    readonly property var _shownEntries: {
        if (!_isArray(entries))
            return [];
        if (_needle === "")
            return entries;
        const out = [];
        for (let i = 0; i < entries.length; ++i) {
            const entry = entries[i];
            if (!entry)
                continue;
            const name = _entryName(entry).toLowerCase();
            if (name.includes(_needle))
                out.push(entry);
        }
        return out;
    }
    readonly property int _shownCount: _shownEntries.length

    readonly property bool _isImageFolder: {
        if (!_isArray(entries) || entries.length === 0)
            return false;
        let fileCount = 0;
        let imageCount = 0;
        for (let i = 0; i < entries.length; ++i) {
            const entry = entries[i];
            if (!entry || entry.isDir === true)
                continue;
            fileCount++;
            if (entry.isImage === true)
                imageCount++;
        }
        return imageCount > 0 && imageCount * 2 >= fileCount;
    }

    readonly property bool _entryExists: {
        const target = fileName.trim();
        if (target === "" || !_isArray(entries))
            return false;
        for (let i = 0; i < entries.length; ++i) {
            const entry = entries[i];
            if (entry && entry.isDir !== true && _entryName(entry) === target)
                return true;
        }
        return false;
    }
    readonly property bool _willReplace: _saving && (fileExists || _entryExists)
    readonly property string _acceptText: {
        if (_folderMode)
            return qsTr("Select");
        if (_saving)
            return _willReplace ? qsTr("Replace") : qsTr("Save");
        return selectedPaths.length > 1 ? qsTr("Open %1").arg(selectedPaths.length) : qsTr("Open");
    }
    readonly property bool _acceptable: {
        if (_folderMode)
            return selectedPaths.length > 0 || _currentPath !== "";
        if (_saving)
            return fileName.trim() !== "";
        return selectedPaths.length > 0;
    }

    readonly property var _filterList: _isArray(filters) ? filters : []
    readonly property string _activeFilterText: {
        if (_filterList.length === 0)
            return "";
        const idx = Math.max(0, Math.min(activeFilterIndex, _filterList.length - 1));
        return _filterLabel(_filterList[idx]);
    }

    readonly property var _navPlaces: {
        if (!_isArray(places))
            return [];
        const out = [];
        for (let i = 0; i < places.length; ++i) {
            const item = places[i];
            if (!item)
                continue;
            if (item.heading === true) {
                out.push({
                    "heading": true,
                    "text": item.text ?? item.name ?? item.label ?? ""
                });
            } else if (item.divider === true) {
                out.push({
                    "divider": true
                });
            } else {
                const path = item.path ?? item.id ?? "";
                const key = item.id !== undefined && item.id !== "" ? String(item.id) : (path !== "" ? String(path) : ("place_" + i));
                out.push({
                    "id": key,
                    "text": item.text ?? item.name ?? item.label ?? "",
                    "icon": item.icon ?? "folder",
                    "count": item.count ?? 0,
                    "path": path
                });
            }
        }
        return out;
    }
    readonly property string _activePlaceKey: {
        if (_currentPath === "")
            return "";
        for (let i = 0; i < _navPlaces.length; ++i) {
            const item = _navPlaces[i];
            if (item.heading === true || item.divider === true)
                continue;
            if (item.path === _currentPath)
                return item.id;
        }
        return "";
    }

    property int _focusedIndex: -1
    property int _anchorIndex: -1
    property bool _creatingFolder: false
    property string _newFolderError: ""
    property bool _syncingSearch: false
    property bool _syncingFileName: false

    function _isArray(value: var): bool {
        return value !== null && value !== undefined && typeof value.length === "number";
    }

    function _containsPath(paths: list<string>, target: string): bool {
        for (let i = 0; i < paths.length; ++i) {
            if (paths[i] === target)
                return true;
        }
        return false;
    }

    function _entryName(entry: var): string {
        return entry ? String(entry.name ?? "") : "";
    }

    function _entryPath(entry: var): string {
        if (!entry)
            return "";
        const path = entry.path;
        return path !== undefined && path !== "" ? String(path) : _entryName(entry);
    }

    function _entryIcon(entry: var): string {
        if (!entry)
            return "file";
        const explicit = entry.icon !== undefined ? String(entry.icon) : "";
        if (explicit !== "" && Icons.has(explicit))
            return explicit;
        if (entry.isDir === true)
            return "folder";
        if (entry.isImage === true)
            return "image";
        return "file";
    }

    function _entrySelectable(entry: var): bool {
        if (!entry || entry.selectable === false)
            return false;
        if (_folderMode && entry.isDir !== true)
            return false;
        return true;
    }

    function _crumbName(crumb: var): string {
        if (typeof crumb === "string")
            return crumb;
        return crumb ? String(crumb.name ?? crumb.text ?? "") : "";
    }

    function _crumbPath(crumb: var): string {
        if (typeof crumb === "string")
            return crumb;
        if (!crumb)
            return "";
        return crumb.path !== undefined && crumb.path !== "" ? String(crumb.path) : _crumbName(crumb);
    }

    function _filterLabel(item: var): string {
        if (typeof item === "string")
            return item;
        return item ? String(item.label ?? item.name ?? item.text ?? "") : "";
    }

    function _entryAt(index: int): var {
        if (index < 0 || index >= _shownCount)
            return null;
        return _shownEntries[index];
    }

    function _requestNavigate(path: string) {
        if (path === "")
            return;
        selectedPaths = [];
        _focusedIndex = -1;
        _anchorIndex = -1;
        navigateRequested(path);
    }

    function _navigateUp() {
        if (_crumbList.length < 2)
            return;
        _requestNavigate(_crumbPath(_crumbList[_crumbList.length - 2]));
    }

    function _selectRange(fromIndex: int, toIndex: int) {
        const start = Math.max(0, Math.min(fromIndex, toIndex));
        const end = Math.min(_shownCount - 1, Math.max(fromIndex, toIndex));
        const next = [];
        for (let i = start; i <= end; ++i) {
            const entry = _shownEntries[i];
            if (!entry || entry.isDir === true || !_entrySelectable(entry))
                continue;
            const path = _entryPath(entry);
            if (path !== "")
                next.push(path);
        }
        selectedPaths = next;
    }

    function _handleEntryClick(index: int, entry: var, shiftHeld: bool) {
        if (!_entrySelectable(entry))
            return;
        _focusedIndex = index;
        const path = _entryPath(entry);
        const isDir = entry.isDir === true;

        if (_saving) {
            if (!isDir) {
                fileName = _entryName(entry);
                selectedPaths = [path];
            }
            _anchorIndex = index;
            return;
        }

        if (_folderMode) {
            if (isDir)
                selectedPaths = [path];
            _anchorIndex = index;
            return;
        }

        // Open mode: clicking a directory highlights it without selecting it as a file.
        if (isDir) {
            selectedPaths = [];
            _anchorIndex = index;
            return;
        }

        if (multiple) {
            if (shiftHeld && _anchorIndex >= 0 && _anchorIndex < _shownCount) {
                _selectRange(_anchorIndex, index);
            } else {
                const next = [];
                let removed = false;
                for (let i = 0; i < selectedPaths.length; ++i) {
                    if (selectedPaths[i] === path) {
                        removed = true;
                    } else {
                        next.push(selectedPaths[i]);
                    }
                }
                if (!removed)
                    next.push(path);
                selectedPaths = next;
                _anchorIndex = index;
            }
        } else {
            selectedPaths = [path];
            _anchorIndex = index;
        }
    }

    function _handleEntryActivate(index: int, entry: var) {
        if (!_entrySelectable(entry))
            return;
        _focusedIndex = index;
        const path = _entryPath(entry);
        if (entry.isDir === true) {
            _requestNavigate(path);
            return;
        }
        if (_saving) {
            fileName = _entryName(entry);
            saveRequested(fileName.trim(), _willReplace);
            return;
        }
        if (!_folderMode) {
            selectedPaths = [path];
            fileSelected([path]);
        }
    }

    function _accept() {
        if (!_acceptable)
            return;
        if (_folderMode) {
            const target = selectedPaths.length > 0 ? selectedPaths[0] : _currentPath;
            folderSelected(target);
            return;
        }
        if (_saving) {
            saveRequested(fileName.trim(), _willReplace);
            return;
        }
        const chosen = [];
        for (let i = 0; i < selectedPaths.length; ++i)
            chosen.push(selectedPaths[i]);
        fileSelected(chosen);
    }

    function _openNewFolder() {
        if (!canCreateFolder)
            return;
        _creatingFolder = true;
        _newFolderError = "";
        newFolderField.text = "";
        newFolderField.forceActiveFocus();
    }

    function _closeNewFolder() {
        _creatingFolder = false;
        _newFolderError = "";
        newFolderField.text = "";
        _focusActiveView();
    }

    function _submitNewFolder() {
        const trimmed = newFolderField.text.trim();
        if (trimmed === "")
            return;
        if (trimmed === "." || trimmed === ".." || trimmed.indexOf("/") >= 0 || trimmed.indexOf("\\") >= 0) {
            _newFolderError = qsTr("Folder name cannot contain path separators");
            return;
        }
        _creatingFolder = false;
        _newFolderError = "";
        newFolderField.text = "";
        newFolderRequested(trimmed);
        _focusActiveView();
    }

    function _focusActiveView() {
        if (_shownCount === 0)
            root.forceActiveFocus();
        else if (effectiveViewMode === "grid")
            gridView.forceActiveFocus();
        else
            listView.forceActiveFocus();
    }

    function _clampFocus() {
        if (_focusedIndex >= _shownCount)
            _focusedIndex = _shownCount > 0 ? 0 : -1;
        _anchorIndex = -1;
    }

    function _moveFocus(delta: int) {
        if (_shownCount === 0)
            return;
        if (_focusedIndex < 0)
            _focusedIndex = delta >= 0 ? 0 : _shownCount - 1;
        else
            _focusedIndex = Math.max(0, Math.min(_focusedIndex + delta, _shownCount - 1));
        if (effectiveViewMode === "grid")
            gridView.positionViewAtIndex(_focusedIndex, GridView.Contain);
        else
            listView.positionViewAtIndex(_focusedIndex, ListView.Contain);
    }

    function _handleViewKey(event: var, grid: bool) {
        if ((event.modifiers & (Qt.AltModifier | Qt.ControlModifier | Qt.MetaModifier)) !== 0)
            return;
        if (event.key === Qt.Key_Down) {
            _moveFocus(grid ? _gridColumns : 1);
            event.accepted = true;
        } else if (event.key === Qt.Key_Up) {
            _moveFocus(grid ? -_gridColumns : -1);
            event.accepted = true;
        } else if (grid && event.key === Qt.Key_Right) {
            _moveFocus(1);
            event.accepted = true;
        } else if (grid && event.key === Qt.Key_Left) {
            _moveFocus(-1);
            event.accepted = true;
        } else if (event.key === Qt.Key_Home) {
            if (_shownCount > 0) {
                _focusedIndex = 0;
                if (grid)
                    gridView.positionViewAtIndex(0, GridView.Contain);
                else
                    listView.positionViewAtIndex(0, ListView.Contain);
            }
            event.accepted = true;
        } else if (event.key === Qt.Key_End) {
            if (_shownCount > 0) {
                _focusedIndex = _shownCount - 1;
                if (grid)
                    gridView.positionViewAtIndex(_focusedIndex, GridView.Contain);
                else
                    listView.positionViewAtIndex(_focusedIndex, ListView.Contain);
            }
            event.accepted = true;
        } else if (event.key === Qt.Key_Space) {
            const entry = _entryAt(_focusedIndex);
            if (entry)
                _handleEntryClick(_focusedIndex, entry, (event.modifiers & Qt.ShiftModifier) !== 0);
            event.accepted = true;
        } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
            const entry = _entryAt(_focusedIndex);
            if (!_saving && !_folderMode && multiple && selectedPaths.length > 1 && entry && entry.isDir !== true && _containsPath(selectedPaths, _entryPath(entry)))
                _accept();
            else if (entry)
                _handleEntryActivate(_focusedIndex, entry);
            else if (_acceptable)
                _accept();
            event.accepted = true;
        } else if (event.key === Qt.Key_Backspace) {
            _navigateUp();
            event.accepted = true;
        }
    }

    implicitWidth: 780
    implicitHeight: 520
    radius: Metrics.radiusSurface
    color: Theme.surface
    border.width: Metrics.lineWidth
    border.color: Theme.line
    clip: true

    Accessible.role: Accessible.Dialog
    Accessible.name: _effectiveTitle

    Component.onCompleted: {
        _syncingSearch = true;
        searchField.text = searchQuery;
        _syncingSearch = false;
        _syncingFileName = true;
        fileNameField.text = fileName;
        _syncingFileName = false;
    }

    onEntriesChanged: _clampFocus()
    on_ShownEntriesChanged: _clampFocus()
    onModeChanged: {
        selectedPaths = [];
        _anchorIndex = -1;
    }
    onMultipleChanged: {
        if (!multiple && selectedPaths.length > 1)
            selectedPaths = [selectedPaths[0]];
    }
    onSearchQueryChanged: {
        if (searchField.text !== searchQuery) {
            _syncingSearch = true;
            searchField.text = searchQuery;
            _syncingSearch = false;
        }
    }
    onFileNameChanged: {
        if (fileNameField.text !== fileName) {
            _syncingFileName = true;
            fileNameField.text = fileName;
            _syncingFileName = false;
        }
    }
    onCanCreateFolderChanged: if (!canCreateFolder && _creatingFolder)
        _creatingFolder = false

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Escape) {
            if (_creatingFolder) {
                _closeNewFolder();
            } else {
                cancelled();
            }
            event.accepted = true;
        } else if (event.key === Qt.Key_F && (event.modifiers & Qt.ControlModifier)) {
            searchField.forceActiveFocus();
            event.accepted = true;
        } else if (event.key === Qt.Key_Up && (event.modifiers & Qt.AltModifier)) {
            _navigateUp();
            event.accepted = true;
        }
    }

    component ThinScrollBar: T.ScrollBar {
        id: bar

        implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
        implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)
        padding: Metrics.space2
        visible: bar.policy !== T.ScrollBar.AlwaysOff
        minimumSize: orientation === Qt.Horizontal ? (width > 0 ? height / width : 0.1) : (height > 0 ? width / height : 0.1)

        contentItem: Rectangle {
            implicitWidth: bar.interactive ? Metrics.space6 : Metrics.space4
            implicitHeight: bar.interactive ? Metrics.space6 : Metrics.space4
            radius: width / 2
            color: bar.pressed ? Theme.text : Theme.muted
            opacity: bar.policy === T.ScrollBar.AlwaysOn || (bar.active && bar.size < 1) ? (bar.hovered || bar.pressed ? 0.8 : 0.45) : 0

            Behavior on opacity {
                Fade {}
            }
        }
    }

    // Sidebar with places and devices.
    Rectangle {
        id: sidebar

        objectName: "sidebar"
        visible: root._navPlaces.length > 0
        width: visible ? root._sidebarWidth : 0
        height: parent.height
        radius: parent.radius
        color: Theme.sidebar
        clip: true

        // Keep the right corners of the sidebar square against the divider.
        Rectangle {
            anchors.right: parent.right
            width: parent.radius
            height: parent.height
            color: parent.color
        }

        Flickable {
            anchors.fill: parent
            anchors.leftMargin: Metrics.space4
            anchors.rightMargin: Metrics.space4
            anchors.topMargin: Metrics.space8
            anchors.bottomMargin: Metrics.space8
            contentHeight: placeList.implicitHeight + 2 * Metrics.space4
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            T.ScrollBar.vertical: ThinScrollBar {}

            NavList {
                id: placeList

                objectName: "placesList"
                x: Metrics.space4
                y: Metrics.space4
                width: Math.max(0, parent.width - 2 * Metrics.space4)
                model: root._navPlaces
                current: root._activePlaceKey
                onPicked: id => {
                    for (let i = 0; i < root._navPlaces.length; ++i) {
                        const item = root._navPlaces[i];
                        if (item.id === id) {
                            root._requestNavigate(item.path !== "" ? item.path : id);
                            return;
                        }
                    }
                }
            }
        }
    }

    Rectangle {
        id: sidebarDivider

        visible: sidebar.visible
        anchors.left: sidebar.right
        width: Metrics.lineWidth
        height: parent.height
        color: Theme.line
    }

    // Main header: title, search, breadcrumbs, toolbar actions and optional new-folder bar.
    Column {
        id: header

        anchors.left: sidebar.visible ? sidebarDivider.right : parent.left
        anchors.leftMargin: Metrics.space16
        anchors.right: parent.right
        anchors.rightMargin: Metrics.space16
        anchors.top: parent.top
        anchors.topMargin: Metrics.space16
        spacing: Metrics.space12

        Item {
            width: parent.width
            height: Math.max(titleText.implicitHeight, searchField.implicitHeight)

            Text {
                id: titleText

                objectName: "title"
                anchors.left: parent.left
                anchors.right: searchField.left
                anchors.rightMargin: Metrics.space12
                anchors.verticalCenter: parent.verticalCenter
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: root._effectiveTitle
                color: Theme.text
                font.family: Metrics.fontUi
                font.pixelSize: Metrics.textHeading
                font.weight: Metrics.weightStrong

                Accessible.role: Accessible.Heading
                Accessible.name: text
            }

            SearchField {
                id: searchField

                objectName: "searchField"
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                width: Math.min(root._searchWidth, Math.max(120, Math.floor(parent.width * 0.4)))
                placeholderText: root._currentFolderName !== "" ? qsTr("Search in %1").arg(root._currentFolderName) : qsTr("Search")
                Accessible.name: placeholderText
                onTextChanged: {
                    if (!root._syncingSearch && root.searchQuery !== text) {
                        root.searchQuery = text;
                        root.searchChanged(text);
                    }
                }
            }
        }

        // Breadcrumbs and folder toolbar.
        Item {
            width: parent.width
            height: Math.max(Metrics.targetMin, Metrics.controlHeight) + 2 * Metrics.space4

            Flickable {
                id: crumbFlick

                anchors.left: parent.left
                anchors.right: toolbar.left
                anchors.rightMargin: Metrics.space8
                anchors.verticalCenter: parent.verticalCenter
                height: parent.height
                contentWidth: crumbRow.implicitWidth
                contentHeight: height
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                onContentWidthChanged: contentX = Math.max(0, contentWidth - width)
                onWidthChanged: contentX = Math.max(0, contentWidth - width)

                Row {
                    id: crumbRow

                    height: parent.height
                    leftPadding: Metrics.space4
                    rightPadding: Metrics.space4
                    spacing: Metrics.space2

                    Repeater {
                        model: root._crumbList

                        Row {
                            id: crumbItem

                            required property int index
                            required property var modelData
                            readonly property bool last: index === root._crumbList.length - 1
                            readonly property string labelText: root._crumbName(modelData)
                            readonly property string targetPath: root._crumbPath(modelData)

                            // Repeater detaches delegate items before destruction, clearing parent to null.
                            anchors.verticalCenter: parent ? parent.verticalCenter : undefined
                            spacing: Metrics.space2

                            Icon {
                                anchors.verticalCenter: parent.verticalCenter
                                visible: crumbItem.index > 0
                                name: "chevronRight"
                                size: Metrics.iconSmall
                                color: Theme.muted
                            }

                            T.AbstractButton {
                                id: crumbButton

                                objectName: "breadcrumb_" + crumbItem.index
                                anchors.verticalCenter: parent.verticalCenter
                                implicitWidth: Math.max(Metrics.targetMin, crumbLabel.width + 2 * Metrics.space8)
                                implicitHeight: Metrics.targetMin
                                hoverEnabled: true
                                scale: down ? Metrics.pressScaleSmall : 1
                                text: crumbItem.labelText
                                onClicked: root._requestNavigate(crumbItem.targetPath)

                                Accessible.role: Accessible.Button
                                Accessible.name: text

                                Behavior on scale {
                                    SnapSpring {
                                        epsilon: 0.002
                                    }
                                }

                                background: Rectangle {
                                    radius: Metrics.radiusInner
                                    color: crumbButton.hovered ? Theme.hover : "transparent"

                                    Behavior on color {
                                        Tint {}
                                    }

                                    FocusRing {
                                        target: crumbButton
                                        around: parent.radius
                                    }
                                }

                                contentItem: Item {
                                    Text {
                                        id: crumbLabel

                                        x: Metrics.space8
                                        width: Math.min(implicitWidth, root._crumbMaxWidth)
                                        anchors.verticalCenter: parent.verticalCenter
                                        elide: Text.ElideMiddle
                                        textFormat: Text.PlainText
                                        text: crumbButton.text
                                        color: crumbItem.last || crumbButton.hovered ? Theme.text : Theme.muted
                                        font.family: Metrics.fontUi
                                        font.pixelSize: Metrics.textBody
                                        font.weight: crumbItem.last ? Metrics.weightStrong : Metrics.weightBody

                                        Behavior on color {
                                            Tint {}
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }

            Row {
                id: toolbar

                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                spacing: Metrics.space4

                IconButton {
                    id: newFolderButton

                    objectName: "newFolderButton"
                    anchors.verticalCenter: parent.verticalCenter
                    visible: root.canCreateFolder
                    iconName: "plus"
                    text: qsTr("New folder")
                    color: root._creatingFolder ? Theme.accent : hovered || down ? Theme.text : Theme.muted
                    onClicked: root._creatingFolder ? root._closeNewFolder() : root._openNewFolder()
                }

                IconButton {
                    id: viewModeButton

                    objectName: "viewModeButton"
                    anchors.verticalCenter: parent.verticalCenter
                    iconName: root.effectiveViewMode === "grid" ? "viewDetails" : "viewIcons"
                    text: root.effectiveViewMode === "grid" ? qsTr("List view") : qsTr("Grid view")
                    onClicked: root.viewMode = root.effectiveViewMode === "grid" ? "list" : "grid"
                }
            }
        }

        // Inline new-folder bar.
        Item {
            id: newFolderBar

            objectName: "newFolderBar"
            visible: root._creatingFolder
            width: parent.width
            height: visible ? Math.max(newFolderField.implicitHeight, newFolderActions.implicitHeight) : 0

            InputField {
                id: newFolderField

                objectName: "newFolderField"
                anchors.left: parent.left
                anchors.right: newFolderActions.left
                anchors.rightMargin: Metrics.gap
                anchors.verticalCenter: parent.verticalCenter
                placeholderText: qsTr("Folder name")
                errorText: root._newFolderError
                Accessible.name: placeholderText
                onTextEdited: if (root._newFolderError !== "")
                    root._newFolderError = ""
                onAccepted: root._submitNewFolder()
                Keys.onEscapePressed: event => {
                    root._closeNewFolder();
                    event.accepted = true;
                }
            }

            Row {
                id: newFolderActions

                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                spacing: Metrics.gap

                PushButton {
                    objectName: "newFolderCancel"
                    flat: true
                    text: qsTr("Cancel")
                    onClicked: root._closeNewFolder()
                    Keys.onReturnPressed: root._closeNewFolder()
                    Keys.onEnterPressed: root._closeNewFolder()
                }

                PushButton {
                    objectName: "newFolderCreate"
                    highlighted: true
                    enabled: newFolderField.text.trim() !== ""
                    text: qsTr("Create")
                    onClicked: root._submitNewFolder()
                    Keys.onReturnPressed: if (enabled)
                        root._submitNewFolder()
                    Keys.onEnterPressed: if (enabled)
                        root._submitNewFolder()
                }
            }
        }
    }

    // File list / thumbnail grid well.
    Rectangle {
        id: well

        anchors.left: header.left
        anchors.right: header.right
        anchors.top: header.bottom
        anchors.topMargin: Metrics.space8
        anchors.bottom: footer.top
        anchors.bottomMargin: Metrics.space12
        radius: Metrics.radiusCard
        color: Theme.card
        clip: true

        ListView {
            id: listView

            objectName: "listView"
            anchors.fill: parent
            anchors.margins: Metrics.space4
            topMargin: Metrics.space4
            bottomMargin: Metrics.space4
            visible: root.effectiveViewMode === "list" && count > 0
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            keyNavigationEnabled: false
            activeFocusOnTab: visible
            model: root.effectiveViewMode === "list" ? root._shownEntries : []
            currentIndex: root._focusedIndex
            highlightFollowsCurrentItem: false

            Accessible.role: Accessible.List
            Accessible.name: qsTr("Files")

            onActiveFocusChanged: if (activeFocus && root._focusedIndex < 0 && count > 0)
                root._focusedIndex = 0
            Keys.onPressed: event => root._handleViewKey(event, false)

            T.ScrollBar.vertical: ThinScrollBar {}

            delegate: Item {
                id: entryRow

                required property int index
                required property var modelData
                readonly property string entryName: root._entryName(modelData)
                readonly property string entryPath: root._entryPath(modelData)
                readonly property bool isDir: modelData && modelData.isDir === true
                readonly property string entrySize: modelData && modelData.size !== undefined ? String(modelData.size) : ""
                readonly property string entryModified: modelData && modelData.modified !== undefined ? String(modelData.modified) : ""
                readonly property bool entrySelectable: root._entrySelectable(modelData)
                readonly property bool entrySelected: !root._saving && root._containsPath(root.selectedPaths, entryPath)
                readonly property bool saveMatch: root._saving && !isDir && entryName !== "" && entryName === root.fileName.trim()
                readonly property bool isFocused: index === root._focusedIndex
                readonly property bool hovered: rowMouse.containsMouse
                readonly property string text: entryName

                objectName: "entryRow_" + index
                x: Metrics.space4
                width: Math.max(0, listView.width - 2 * Metrics.space4)
                height: Metrics.listRowHeight
                enabled: entrySelectable
                opacity: entrySelectable ? 1 : Theme.disabled

                Accessible.role: Accessible.ListItem
                Accessible.name: entryName
                Accessible.selected: entrySelected || saveMatch

                Rectangle {
                    anchors.fill: parent
                    radius: Metrics.radiusControl
                    color: entryRow.entrySelected || entryRow.saveMatch ? Theme.selected : entryRow.hovered ? Theme.hover : "transparent"

                    Behavior on color {
                        Tint {}
                    }

                    FocusRing {
                        target: null
                        around: parent.radius
                        visible: listView.activeFocus && entryRow.isFocused
                    }
                }

                Item {
                    anchors.fill: parent
                    Icon {
                        id: rowIcon

                        x: Metrics.padRow
                        anchors.verticalCenter: parent.verticalCenter
                        name: root._entryIcon(entryRow.modelData)
                        size: Metrics.iconSmall
                        color: entryRow.entrySelected ? Theme.accent : entryRow.isDir ? Theme.text : Theme.muted

                        Behavior on color {
                            Tint {}
                        }
                    }

                    Text {
                        objectName: "entryRowName"
                        anchors.left: rowIcon.right
                        anchors.leftMargin: Metrics.iconGap
                        anchors.right: rowTrailing.left
                        anchors.rightMargin: Metrics.space8
                        anchors.verticalCenter: parent.verticalCenter
                        text: entryRow.entryName
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                        color: entryRow.entrySelected ? Theme.accent : Theme.text
                        font.family: Metrics.fontUi
                        font.pixelSize: Metrics.textRow
                        font.weight: entryRow.isDir ? Metrics.weightStrong : Metrics.weightBody

                        Behavior on color {
                            Tint {}
                        }
                    }

                    Row {
                        id: rowTrailing

                        anchors.right: parent.right
                        anchors.rightMargin: Metrics.space10
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: Metrics.space10

                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            visible: entryRow.entrySize !== ""
                            text: entryRow.entrySize
                            textFormat: Text.PlainText
                            color: Theme.muted
                            font.family: Metrics.fontMono
                            font.pixelSize: Metrics.textLabel
                            font.weight: Metrics.weightBody
                        }

                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            visible: entryRow.entryModified !== ""
                            text: entryRow.entryModified
                            textFormat: Text.PlainText
                            color: Theme.muted
                            font.family: Metrics.fontUi
                            font.pixelSize: Metrics.textLabel
                            font.weight: Metrics.weightBody
                        }

                        Icon {
                            anchors.verticalCenter: parent.verticalCenter
                            name: "check"
                            size: Metrics.iconSmall
                            color: Theme.accent
                            opacity: entryRow.entrySelected ? 1 : 0
                            scale: entryRow.entrySelected ? 1 : 0.4

                            Behavior on opacity {
                                Fade {}
                            }
                            Behavior on scale {
                                FlowSpring {
                                    epsilon: 0.002
                                }
                            }
                        }
                    }
                }

                MouseArea {
                    id: rowMouse

                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: mouse => {
                        listView.forceActiveFocus();
                        root._handleEntryClick(entryRow.index, entryRow.modelData, (mouse.modifiers & Qt.ShiftModifier) !== 0);
                    }
                    onDoubleClicked: root._handleEntryActivate(entryRow.index, entryRow.modelData)
                }
            }
        }

        GridView {
            id: gridView

            objectName: "gridView"
            anchors.fill: parent
            anchors.margins: Metrics.space6
            visible: root.effectiveViewMode === "grid" && count > 0
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            keyNavigationEnabled: false
            activeFocusOnTab: visible
            cellWidth: Math.max(1, Math.floor(width / root._gridColumns))
            cellHeight: Math.max(1, Math.round(Math.max(1, cellWidth - Metrics.space8) * 10 / 16) + Metrics.lineLabel + Metrics.space12)
            model: root.effectiveViewMode === "grid" ? root._shownEntries : []
            currentIndex: root._focusedIndex

            Accessible.role: Accessible.List
            Accessible.name: qsTr("Files")

            onActiveFocusChanged: if (activeFocus && root._focusedIndex < 0 && count > 0)
                root._focusedIndex = 0
            Keys.onPressed: event => root._handleViewKey(event, true)

            T.ScrollBar.vertical: ThinScrollBar {}

            delegate: Item {
                id: entryTile

                required property int index
                required property var modelData
                readonly property string entryName: root._entryName(modelData)
                readonly property string entryPath: root._entryPath(modelData)
                readonly property bool isDir: modelData && modelData.isDir === true
                readonly property bool isImage: modelData && modelData.isImage === true
                readonly property string entryThumbnail: modelData && modelData.thumbnail !== undefined ? String(modelData.thumbnail) : ""
                readonly property bool entrySelectable: root._entrySelectable(modelData)
                readonly property bool entrySelected: !root._saving && root._containsPath(root.selectedPaths, entryPath)
                readonly property bool saveMatch: root._saving && !isDir && entryName !== "" && entryName === root.fileName.trim()
                readonly property bool isFocused: index === root._focusedIndex
                readonly property bool hovered: tileMouse.containsMouse
                readonly property string text: entryName

                objectName: "entryTile_" + index
                width: gridView.cellWidth
                height: gridView.cellHeight
                enabled: entrySelectable
                opacity: entrySelectable ? 1 : Theme.disabled

                Accessible.role: Accessible.ListItem
                Accessible.name: entryName
                Accessible.selected: entrySelected || saveMatch

                Item {
                    anchors.fill: parent
                    anchors.margins: Metrics.space4

                    Rectangle {
                        id: thumbFrame

                        width: parent.width
                        height: Math.max(1, Math.round(width * 10 / 16))
                        radius: Metrics.radiusControl
                        color: entryTile.isImage ? Theme.tint(Theme.accent, 0.14) : Theme.field
                        border.width: Metrics.lineWidth
                        border.color: entryTile.hovered ? Theme.muted : Theme.line

                        Behavior on border.color {
                            Tint {}
                        }

                        Loader {
                            anchors.fill: parent
                            anchors.margins: Metrics.lineWidth
                            active: entryTile.entryThumbnail !== ""

                            sourceComponent: Artwork {
                                source: entryTile.entryThumbnail
                                icon: root._entryIcon(entryTile.modelData)
                                tone: entryTile.isImage ? Theme.accent : Theme.muted
                                radius: Math.max(0, thumbFrame.radius - Metrics.lineWidth)
                            }
                        }

                        Icon {
                            anchors.centerIn: parent
                            visible: entryTile.entryThumbnail === ""
                            name: root._entryIcon(entryTile.modelData)
                            size: Metrics.iconLarge
                            color: entryTile.isDir ? Theme.text : Theme.muted
                        }

                        Rectangle {
                            anchors.fill: parent
                            radius: thumbFrame.radius
                            color: "transparent"
                            visible: entryTile.entrySelected || entryTile.saveMatch
                            border.width: Metrics.focusWidth
                            border.color: Theme.accent
                        }

                        Rectangle {
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.margins: Metrics.space6
                            width: Metrics.space20
                            height: Metrics.space20
                            radius: width / 2
                            color: Theme.accent
                            visible: entryTile.entrySelected

                            Icon {
                                anchors.centerIn: parent
                                name: "check"
                                size: Metrics.space12
                                color: Theme.ink
                            }
                        }

                        FocusRing {
                            target: null
                            around: thumbFrame.radius
                            visible: gridView.activeFocus && entryTile.isFocused
                        }
                    }

                    Text {
                        objectName: "entryTileName"
                        anchors.top: thumbFrame.bottom
                        anchors.topMargin: Metrics.space4
                        width: parent.width
                        elide: Text.ElideMiddle
                        textFormat: Text.PlainText
                        text: entryTile.entryName
                        color: entryTile.entrySelected ? Theme.accent : Theme.text
                        font.family: Metrics.fontUi
                        font.pixelSize: Metrics.textLabel
                        font.weight: entryTile.entrySelected ? Metrics.weightStrong : Metrics.weightBody

                        Behavior on color {
                            Tint {}
                        }
                    }
                }

                MouseArea {
                    id: tileMouse

                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: mouse => {
                        gridView.forceActiveFocus();
                        root._handleEntryClick(entryTile.index, entryTile.modelData, (mouse.modifiers & Qt.ShiftModifier) !== 0);
                    }
                    onDoubleClicked: root._handleEntryActivate(entryTile.index, entryTile.modelData)
                }
            }
        }

        Loader {
            id: emptyLoader

            objectName: "emptyState"
            anchors.fill: parent
            active: root._shownCount === 0

            sourceComponent: EmptyState {
                iconName: root._needle !== "" ? "search" : "folder"
                text: root._needle !== "" ? qsTr("No match") : qsTr("No files")
            }
        }
    }

    // Footer: file name field in save mode, filter dropdown, Cancel and primary action buttons.
    Item {
        id: footer

        anchors.left: header.left
        anchors.right: header.right
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Metrics.space16
        height: Math.max(Metrics.fieldHeight, Metrics.controlHeight)

        InputField {
            id: fileNameField

            objectName: "fileNameField"
            anchors.left: parent.left
            anchors.right: filterButton.visible ? filterButton.left : answers.left
            anchors.rightMargin: Metrics.gap
            anchors.verticalCenter: parent.verticalCenter
            visible: root._saving
            placeholderText: qsTr("File name")
            Accessible.name: placeholderText
            onTextChanged: {
                if (!root._syncingFileName && root.fileName !== text)
                    root.fileName = text;
            }
            onAccepted: root._accept()
        }

        T.AbstractButton {
            id: filterButton

            objectName: "filterButton"
            anchors.left: root._saving ? undefined : parent.left
            anchors.right: root._saving ? answers.left : undefined
            anchors.rightMargin: root._saving ? Metrics.gap : 0
            anchors.verticalCenter: parent.verticalCenter
            visible: !root._folderMode && root._filterList.length > 0
            width: Math.min(root._filterWidth, Math.max(120, Math.floor(parent.width * 0.35)))
            implicitHeight: Math.max(Metrics.targetMin, Metrics.controlHeight)
            hoverEnabled: true
            text: root._activeFilterText
            onClicked: filterPopup.visible ? filterPopup.close() : filterPopup.open()
            Keys.onReturnPressed: filterPopup.visible ? filterPopup.close() : filterPopup.open()
            Keys.onEnterPressed: filterPopup.visible ? filterPopup.close() : filterPopup.open()
            Keys.onDownPressed: if (!filterPopup.visible)
                filterPopup.open()

            Accessible.role: Accessible.ComboBox
            Accessible.name: qsTr("File type")

            background: Rectangle {
                implicitHeight: Metrics.controlHeight
                radius: Metrics.radiusControl - 1
                color: filterButton.hovered || filterPopup.visible ? Theme.track : Theme.field

                Behavior on color {
                    Tint {}
                }

                FocusRing {
                    target: filterButton
                    around: parent.radius
                }
            }

            contentItem: Item {
                Text {
                    anchors.left: parent.left
                    anchors.leftMargin: Metrics.space12
                    anchors.right: filterChevron.left
                    anchors.rightMargin: Metrics.space6
                    anchors.verticalCenter: parent.verticalCenter
                    text: filterButton.text
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    color: Theme.text
                    font.family: Metrics.fontUi
                    font.pixelSize: Metrics.textBody
                    font.weight: Metrics.weightStrong
                }

                Icon {
                    id: filterChevron

                    anchors.right: parent.right
                    anchors.rightMargin: Metrics.space10
                    anchors.verticalCenter: parent.verticalCenter
                    name: "chevronDown"
                    size: Metrics.iconSmall
                    color: Theme.muted
                    rotation: filterPopup.visible ? 180 : 0

                    Behavior on rotation {
                        FlowSpring {}
                    }
                }
            }

            ListPopup {
                id: filterPopup

                objectName: "filterPopup"
                y: -implicitHeight - Metrics.space6
                width: Math.max(filterButton.width, implicitWidth)
                model: root._filterList.map((entry, idx) => ({
                            "text": root._filterLabel(entry),
                            "checked": idx === root.activeFilterIndex
                        }))
                current: root.activeFilterIndex
                onAboutToShow: current = root.activeFilterIndex
                onPicked: index => {
                    filterPopup.close();
                    if (root.activeFilterIndex !== index) {
                        root.activeFilterIndex = index;
                        root.filterChanged(index);
                    }
                }
            }
        }

        Row {
            id: answers

            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            spacing: Metrics.gap

            PushButton {
                id: cancelButton

                objectName: "cancelButton"
                flat: true
                text: qsTr("Cancel")
                onClicked: root.cancelled()
                Keys.onReturnPressed: root.cancelled()
                Keys.onEnterPressed: root.cancelled()
            }

            PushButton {
                id: acceptButton

                objectName: "acceptButton"
                highlighted: true
                enabled: root._acceptable
                text: root._acceptText
                onClicked: root._accept()
                Keys.onReturnPressed: if (enabled)
                    root._accept()
                Keys.onEnterPressed: if (enabled)
                    root._accept()
            }
        }
    }
}

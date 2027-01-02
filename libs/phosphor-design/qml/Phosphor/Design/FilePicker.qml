// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: LGPL-2.1-or-later

import QtQuick
import QtQuick.Templates as T

// A model-driven file picker for open, save, saveFiles and folder modes. The host supplies places,
// breadcrumbs, entries, filters and portal choices, and handles user actions through signals.
//
// `mode` is "open", "save", "saveFiles" or "folder". In "open" mode, `multiple` lets the user
// select more than one file and puts the count in the primary button ("Open N"). In "save" mode,
// a name that matches an existing file (via `fileExists` or a non-directory item in `entries`)
// turns the primary button into "Replace". In "saveFiles" mode, `saveFiles` lists the files to
// write into the open folder: non-conflicting files render dim, conflicting files show an amber
// tint and a "Replace" chip, a warning banner lists the conflicts, and the primary button says
// "Replace N existing" or "Save N files". In "folder" mode, files are dim and cannot be selected,
// and the primary button says "Select".
//
// Each entry of `places` is `{ heading, text }`, `{ divider }`, or `{ id, text, icon, path,
// detail, ejectable }`. `detail` shows a device capacity, and `ejectable` adds a button that emits
// `ejectRequested(id)`.
//
// `choices` holds extra portal options as `{ id, label, options, value }`. An entry with `options`
// shows a dropdown menu, and an entry with no `options` shows a check box. Changing either emits
// `choiceChanged(id, value)`.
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

    // "open", "save", "saveFiles" or "folder".
    property string mode: "open"
    property string title: ""
    property bool multiple: false
    property string currentPath: ""
    property var places: []
    property var breadcrumbs: []
    property var entries: []
    property var filters: []
    property int activeFilterIndex: 0
    property var choices: []
    property list<string> saveFiles: []
    property list<string> conflictingFiles: []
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
    signal saveFilesRequested(string folderPath, bool replace)
    signal folderSelected(string path)
    signal newFolderRequested(string name)
    signal filterChanged(int index)
    signal choiceChanged(string id, string value)
    signal ejectRequested(string id)
    signal searchChanged(string query)
    signal cancelled

    readonly property real _sidebarWidth: 224
    readonly property real _searchWidth: 196
    readonly property real _filterWidth: 190
    readonly property real _choiceMenuMaxWidth: 220
    readonly property real _choiceLabelMaxWidth: 180
    readonly property real _crumbMaxWidth: 200
    readonly property int _gridColumns: 4

    readonly property bool _saving: mode === "save"
    readonly property bool _savingFiles: mode === "saveFiles"
    readonly property bool _folderMode: mode === "folder"
    readonly property var _saveFileList: {
        if (!_isArray(saveFiles))
            return [];
        const out = [];
        for (let i = 0; i < saveFiles.length; ++i) {
            const name = String(saveFiles[i] ?? "");
            if (name !== "")
                out.push(name);
        }
        return out;
    }
    readonly property var _choiceList: {
        if (!_isArray(choices))
            return [];
        const out = [];
        for (let i = 0; i < choices.length; ++i) {
            const item = choices[i];
            if (item && String(item.id ?? "").trim() !== "")
                out.push(item);
        }
        return out;
    }
    readonly property var _conflictFiles: {
        if (!_savingFiles || _saveFileList.length === 0)
            return [];
        const present = Object.create(null);
        if (_isArray(entries)) {
            for (let i = 0; i < entries.length; ++i) {
                const entry = entries[i];
                if (entry && entry.isDir !== true) {
                    const name = _entryName(entry);
                    if (name !== "")
                        present[name] = true;
                }
            }
        }
        if (_isArray(conflictingFiles)) {
            for (let i = 0; i < conflictingFiles.length; ++i) {
                const name = String(conflictingFiles[i] ?? "");
                if (name !== "")
                    present[name] = true;
            }
        }
        const out = [];
        const seen = Object.create(null);
        for (let i = 0; i < _saveFileList.length; ++i) {
            const name = _saveFileList[i];
            if (present[name] === true && seen[name] !== true) {
                seen[name] = true;
                out.push(name);
            }
        }
        return out;
    }
    readonly property int _conflictCount: _conflictFiles.length
    readonly property string _conflictMessage: {
        if (_conflictCount === 0)
            return "";
        const folder = _currentFolderName !== "" ? _currentFolderName : qsTr("this folder");
        if (_conflictCount === 1)
            return qsTr("%1 already exists in %2. Saving replaces it.").arg(_conflictFiles[0]).arg(folder);
        if (_conflictCount === 2)
            return qsTr("2 files already exist in %1. Saving replaces %2 and %3.").arg(folder).arg(_conflictFiles[0]).arg(_conflictFiles[1]);
        return qsTr("%n files already exist in %1. Saving replaces them.", "", _conflictCount).arg(folder);
    }
    readonly property string _effectiveTitle: {
        if (title !== "")
            return title;
        if (_savingFiles)
            return _saveFileList.length === 1 ? qsTr("Save file") : _saveFileList.length > 1 ? qsTr("Save %n files", "", _saveFileList.length) : qsTr("Save files");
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
        if (_savingFiles) {
            if (_conflictCount > 0)
                return qsTr("Replace %n existing", "", _conflictCount);
            return _saveFileList.length === 1 ? qsTr("Save 1 file") : qsTr("Save %n files", "", _saveFileList.length);
        }
        if (_saving)
            return _willReplace ? qsTr("Replace") : qsTr("Save");
        return selectedPaths.length > 1 ? qsTr("Open %1").arg(selectedPaths.length) : qsTr("Open");
    }
    readonly property bool _acceptable: {
        if (_folderMode)
            return selectedPaths.length > 0 || _currentPath !== "";
        if (_savingFiles)
            return _saveFileList.length > 0 && _currentPath !== "";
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
                    "path": path,
                    "detail": item.detail !== undefined ? String(item.detail) : "",
                    "ejectable": item.ejectable === true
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
    property Item _currentPlaceRow: null
    property var _choiceValues: Object.create(null)

    function _choiceOptions(choice: var): var {
        if (!choice || !_isArray(choice.options) || choice.options.length === 0)
            return [];
        const out = [];
        for (let i = 0; i < choice.options.length; ++i) {
            const option = choice.options[i];
            if (typeof option === "string") {
                out.push({
                    "id": option,
                    "label": option
                });
            } else if (option) {
                const optId = String(option.id ?? option.label ?? "");
                const optLabel = String(option.label ?? option.id ?? "");
                out.push({
                    "id": optId,
                    "label": optLabel
                });
            }
        }
        return out;
    }

    function _choiceValue(choice: var): var {
        if (!choice)
            return "";
        const key = String(choice.id ?? "");
        if (key !== "" && _choiceValues && _choiceValues[key] !== undefined)
            return _choiceValues[key];
        return choice.value;
    }

    function _choiceBool(choice: var): bool {
        const value = _choiceValue(choice);
        return value === true || value === "true";
    }

    function _choiceOptionIndex(choice: var): int {
        const options = _choiceOptions(choice);
        const value = String(_choiceValue(choice) ?? "");
        for (let i = 0; i < options.length; ++i) {
            if (options[i].id === value)
                return i;
        }
        for (let i = 0; i < options.length; ++i) {
            if (options[i].label === value)
                return i;
        }
        return 0;
    }

    function _setChoice(id: string, value: string) {
        if (id === "")
            return;
        const next = Object.assign(Object.create(null), _choiceValues);
        next[id] = value;
        _choiceValues = next;
        choiceChanged(id, value);
    }

    function _entryIsConflict(entry: var): bool {
        if (!_savingFiles || !entry || entry.isDir === true)
            return false;
        const name = _entryName(entry);
        return name !== "" && _conflictFiles.indexOf(name) >= 0;
    }

    function _isArray(value: var): bool {
        return value !== null && value !== undefined && typeof value !== "string" && typeof value.length === "number";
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
        if ((_folderMode || _savingFiles) && entry.isDir !== true)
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

        if (_savingFiles) {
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
        if (_savingFiles) {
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
        if (_savingFiles) {
            saveFilesRequested(_currentPath, _conflictCount > 0);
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
        // A held key that opens a folder must not also choose that folder.
        if (event.isAutoRepeat && (event.key === Qt.Key_Space || event.key === Qt.Key_Return || event.key === Qt.Key_Enter)) {
            event.accepted = true;
            return;
        }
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
            if (_savingFiles) {
                if (entry && entry.isDir === true)
                    _handleEntryActivate(_focusedIndex, entry);
                else if (_acceptable)
                    _accept();
            } else if (!_saving && !_folderMode && !_savingFiles && multiple && selectedPaths.length > 1 && entry && entry.isDir !== true && _containsPath(selectedPaths, _entryPath(entry))) {
                _accept();
            } else if (entry) {
                _handleEntryActivate(_focusedIndex, entry);
            } else if (_acceptable) {
                _accept();
            }
            event.accepted = true;
        } else if (event.key === Qt.Key_Backspace) {
            _navigateUp();
            event.accepted = true;
        }
    }

    implicitWidth: 820
    implicitHeight: 540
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
    onChoicesChanged: _choiceValues = Object.create(null)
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
            // A held key that closes the bar for a new folder must not also cancel the picker.
            if (!event.isAutoRepeat) {
                if (_creatingFolder)
                    _closeNewFolder();
                else
                    cancelled();
            }
            event.accepted = true;
        } else if (event.key === Qt.Key_F && (event.modifiers & Qt.ControlModifier)) {
            searchField.forceActiveFocus();
            event.accepted = true;
        } else if (event.key === Qt.Key_Up && (event.modifiers & Qt.AltModifier)) {
            _navigateUp();
            event.accepted = true;
        } else if ((event.key === Qt.Key_Return || event.key === Qt.Key_Enter) && root.activeFocus && !root._creatingFolder && (root._savingFiles || root._folderMode) && root._acceptable) {
            if (!event.isAutoRepeat)
                _accept();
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
            id: sideScroll

            anchors.fill: parent
            anchors.leftMargin: Metrics.space4
            anchors.rightMargin: Metrics.space4
            anchors.topMargin: Metrics.space8
            anchors.bottomMargin: Metrics.space8
            contentHeight: placeList.height + 2 * Metrics.space4
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            T.ScrollBar.vertical: ThinScrollBar {}

            Item {
                id: placeList

                objectName: "placesList"
                readonly property Item currentItem: root._currentPlaceRow

                x: Metrics.space4
                y: Metrics.space4
                width: Math.max(0, sideScroll.width - 2 * Metrics.space4)
                height: placeColumn.height

                StretchIndicator {
                    id: sideIndicator

                    anchors.fill: parent
                    vertical: true
                    target: root._currentPlaceRow
                    color: Theme.selected
                    radius: Metrics.radiusControl
                }

                Column {
                    id: placeColumn

                    width: parent.width

                    Repeater {
                        model: root._navPlaces

                        Item {
                            id: placeEntry

                            required property var modelData
                            required property int index
                            readonly property bool isDivider: Boolean(modelData) && modelData.divider === true
                            readonly property bool isHeading: Boolean(modelData) && modelData.heading === true
                            readonly property bool isItem: Boolean(modelData) && !isDivider && !isHeading
                            readonly property string itemId: isItem && modelData ? String(modelData.id ?? "") : ""
                            readonly property string labelText: modelData ? String(modelData.text ?? "") : ""
                            readonly property string itemPath: isItem && modelData ? String(modelData.path ?? "") : ""
                            readonly property string itemIcon: isItem && modelData ? String(modelData.icon ?? "") : ""
                            readonly property bool isCurrent: isItem && itemId !== "" && itemId === root._activePlaceKey
                            readonly property bool hasEject: isItem && Boolean(modelData) && modelData.ejectable === true
                            readonly property string detailText: isItem && modelData ? String(modelData.detail ?? "") : ""

                            width: placeColumn.width
                            height: isDivider ? Metrics.space12 : isHeading ? (index > 0 ? Metrics.space12 : 0) + Metrics.lineCaption + Metrics.space8 : Metrics.navRowHeight
                            onIsCurrentChanged: {
                                if (isCurrent)
                                    root._currentPlaceRow = placeEntry;
                                else if (root._currentPlaceRow === placeEntry)
                                    root._currentPlaceRow = null;
                            }
                            onYChanged: if (isCurrent)
                                sideIndicator.reposition()
                            Component.onCompleted: if (isCurrent)
                                root._currentPlaceRow = placeEntry
                            Component.onDestruction: if (root._currentPlaceRow === placeEntry)
                                root._currentPlaceRow = null

                            Rectangle {
                                x: Metrics.padRow
                                width: parent.width - 2 * Metrics.padRow
                                height: Metrics.lineWidth
                                anchors.verticalCenter: parent.verticalCenter
                                visible: placeEntry.isDivider
                                color: Theme.line
                            }

                            Text {
                                x: Metrics.padRow
                                width: parent.width - 2 * Metrics.padRow
                                anchors.bottom: parent.bottom
                                anchors.bottomMargin: Metrics.space4
                                visible: placeEntry.isHeading
                                text: placeEntry.isHeading ? placeEntry.labelText : ""
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                                color: Theme.muted
                                font.family: Metrics.fontUi
                                font.pixelSize: Metrics.textCaption
                                font.weight: Metrics.weightStrong

                                Accessible.role: Accessible.Heading
                                Accessible.name: text
                            }

                            T.AbstractButton {
                                id: placeRow

                                Keys.forwardTo: HeldKeys

                                objectName: placeEntry.isItem ? ("placeRow_" + placeEntry.itemId) : ""
                                anchors.fill: parent
                                visible: placeEntry.isItem
                                hoverEnabled: true
                                leftPadding: Metrics.padRow
                                rightPadding: placeEntry.hasEject ? ejectButton.width + Metrics.space8 : Metrics.space8
                                text: placeEntry.labelText
                                onClicked: root._requestNavigate(placeEntry.itemPath !== "" ? placeEntry.itemPath : placeEntry.itemId)

                                Accessible.role: Accessible.Button
                                Accessible.name: text

                                contentItem: Item {
                                    Icon {
                                        id: placeGlyph

                                        anchors.verticalCenter: parent.verticalCenter
                                        visible: placeEntry.itemIcon !== ""
                                        name: placeEntry.itemIcon
                                        size: Metrics.iconSmall
                                        color: placeEntry.isCurrent ? Theme.accent : placeLabel.color

                                        Behavior on color {
                                            Tint {}
                                        }
                                    }

                                    Text {
                                        id: placeLabel

                                        anchors.left: placeGlyph.visible ? placeGlyph.right : parent.left
                                        anchors.leftMargin: placeGlyph.visible ? Metrics.iconGap : 0
                                        anchors.right: placeDetail.visible ? placeDetail.left : parent.right
                                        anchors.rightMargin: placeDetail.visible ? Metrics.space6 : 0
                                        anchors.verticalCenter: parent.verticalCenter
                                        text: placeEntry.labelText
                                        textFormat: Text.PlainText
                                        elide: Text.ElideRight
                                        color: placeEntry.isCurrent || (placeRow.enabled && placeRow.hovered) ? Theme.text : Theme.muted
                                        font.family: Metrics.fontUi
                                        font.pixelSize: Metrics.textBody
                                        font.weight: Metrics.weightStrong

                                        Behavior on color {
                                            Tint {}
                                        }
                                    }

                                    Text {
                                        id: placeDetail

                                        objectName: placeEntry.detailText !== "" ? ("placeDetail_" + placeEntry.itemId) : ""
                                        anchors.right: parent.right
                                        anchors.verticalCenter: parent.verticalCenter
                                        visible: placeEntry.detailText !== ""
                                        text: placeEntry.detailText
                                        textFormat: Text.PlainText
                                        color: Theme.muted
                                        font.family: Metrics.fontMono
                                        font.pixelSize: Metrics.textCaption
                                        font.weight: Metrics.weightBody
                                    }
                                }

                                background: Rectangle {
                                    radius: Metrics.radiusControl
                                    color: (placeRow.enabled && placeRow.hovered) && !placeEntry.isCurrent ? Theme.hover : "transparent"

                                    Behavior on color {
                                        Tint {}
                                    }

                                    FocusRing {
                                        target: placeRow
                                        around: parent.radius
                                    }
                                }
                            }

                            IconButton {
                                id: ejectButton

                                objectName: placeEntry.hasEject ? ("ejectButton_" + placeEntry.itemId) : ""
                                anchors.right: parent.right
                                anchors.rightMargin: Metrics.space4
                                anchors.verticalCenter: parent.verticalCenter
                                visible: placeEntry.hasEject
                                hoverEnabled: true
                                iconName: "unplug"
                                text: qsTr("Eject %1").arg(placeEntry.labelText)
                                onClicked: if (placeEntry.itemId !== "")
                                    root.ejectRequested(placeEntry.itemId)
                            }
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

                                Keys.forwardTo: HeldKeys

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
                                    color: crumbButton.enabled && crumbButton.hovered ? Theme.hover : "transparent"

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
                                        color: crumbItem.last || (crumbButton.enabled && crumbButton.hovered) ? Theme.text : Theme.muted
                                        font.family: Metrics.fontUi
                                        font.pixelSize: Metrics.textBody
                                        font.weight: crumbItem.last ? Metrics.weightStrong : Metrics.weightBody
                                        // A folder name can have "--". The ligatures of the font show it as one dash.
                                        font.features: {
                                            "liga": 0
                                        }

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
                    color: root._creatingFolder ? Theme.accent : (enabled && hovered) || down ? Theme.text : Theme.muted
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
            // The field passes Return on after `accepted`. The picker can then have the focus, and must not accept.
            Keys.onReturnPressed: event => event.accepted = true
            Keys.onEnterPressed: event => event.accepted = true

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
                    if (!event.isAutoRepeat)
                        root._closeNewFolder();
                    event.accepted = true;
                }
            }

            Row {
                id: newFolderActions

                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                spacing: Metrics.gap

                AnswerButton {
                    objectName: "newFolderCancel"
                    flat: true
                    text: qsTr("Cancel")
                    onTaken: root._closeNewFolder()
                }

                AnswerButton {
                    objectName: "newFolderCreate"
                    highlighted: true
                    enabled: newFolderField.text.trim() !== ""
                    text: qsTr("Create")
                    onTaken: root._submitNewFolder()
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
        anchors.bottom: bottomBand.top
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
                readonly property bool isDir: Boolean(modelData) && modelData.isDir === true
                readonly property string entrySize: modelData && modelData.size !== undefined ? String(modelData.size) : ""
                readonly property string entryModified: modelData && modelData.modified !== undefined ? String(modelData.modified) : ""
                readonly property bool entrySelectable: root._entrySelectable(modelData)
                readonly property bool isConflict: root._entryIsConflict(modelData)
                readonly property bool isDimmed: !entrySelectable && !isConflict
                readonly property bool entrySelected: !root._saving && !root._savingFiles && root._containsPath(root.selectedPaths, entryPath)
                readonly property bool saveMatch: root._saving && !isDir && entryName !== "" && entryName === root.fileName.trim()
                readonly property bool isFocused: index === root._focusedIndex
                readonly property bool hovered: rowMouse.containsMouse
                readonly property string text: entryName

                objectName: "entryRow_" + index
                x: Metrics.space4
                width: Math.max(0, listView.width - 2 * Metrics.space4)
                height: Metrics.listRowHeight
                enabled: entrySelectable
                opacity: isDimmed ? Theme.disabled : 1

                Accessible.role: Accessible.ListItem
                Accessible.name: entryName
                Accessible.selected: entrySelected || saveMatch

                Rectangle {
                    anchors.fill: parent
                    radius: Metrics.radiusControl
                    color: entryRow.isConflict ? Theme.tint(Theme.warning, 0.12) : (entryRow.entrySelected || entryRow.saveMatch ? Theme.selected : entryRow.enabled && entryRow.hovered ? Theme.hover : "transparent")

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
                        // It can show the name of a file. The ligatures of the font show "--" as one dash.
                        font.features: {
                            "liga": 0
                        }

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

                        Chip {
                            objectName: "conflictChip_" + entryRow.index
                            anchors.verticalCenter: parent.verticalCenter
                            visible: entryRow.isConflict
                            text: qsTr("Replace")
                            tone: "warning"
                        }

                        Icon {
                            anchors.verticalCenter: parent.verticalCenter
                            visible: !entryRow.isConflict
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
                readonly property bool isDir: Boolean(modelData) && modelData.isDir === true
                readonly property bool isImage: Boolean(modelData) && modelData.isImage === true
                readonly property string entryThumbnail: modelData && modelData.thumbnail !== undefined ? String(modelData.thumbnail) : ""
                readonly property bool entrySelectable: root._entrySelectable(modelData)
                readonly property bool isConflict: root._entryIsConflict(modelData)
                readonly property bool isDimmed: !entrySelectable && !isConflict
                readonly property bool entrySelected: !root._saving && !root._savingFiles && root._containsPath(root.selectedPaths, entryPath)
                readonly property bool saveMatch: root._saving && !isDir && entryName !== "" && entryName === root.fileName.trim()
                readonly property bool isFocused: index === root._focusedIndex
                readonly property bool hovered: tileMouse.containsMouse
                readonly property string text: entryName

                objectName: "entryTile_" + index
                width: gridView.cellWidth
                height: gridView.cellHeight
                enabled: entrySelectable
                opacity: isDimmed ? Theme.disabled : 1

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
                        border.color: entryTile.enabled && entryTile.hovered ? Theme.muted : Theme.line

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
                            color: entryTile.isConflict ? Theme.tint(Theme.warning, 0.12) : "transparent"
                            visible: entryTile.entrySelected || entryTile.saveMatch || entryTile.isConflict
                            border.width: Metrics.focusWidth
                            border.color: entryTile.isConflict ? Theme.warning : Theme.accent
                        }

                        Chip {
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.margins: Metrics.space6
                            visible: entryTile.isConflict
                            text: qsTr("Replace")
                            tone: "warning"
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
                        // It can show the name of a file. The ligatures of the font show "--" as one dash.
                        font.features: {
                            "liga": 0
                        }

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

    // Bottom bands: SaveFiles conflict banner, portal choices, hairline divider, and footer.
    Column {
        id: bottomBand

        anchors.left: header.left
        anchors.right: header.right
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Metrics.space16
        spacing: Metrics.space10

        InlineMessage {
            id: conflictBanner

            objectName: "conflictBanner"
            width: parent.width
            visible: root._savingFiles && root._conflictCount > 0
            kind: "warning"
            text: root._conflictMessage
        }

        // Portal choices (menus and check boxes) stay above the footer so the action row stays calm.
        Flow {
            id: choicesFlow

            objectName: "choicesFlow"
            width: parent.width
            visible: root._choiceList.length > 0
            spacing: Metrics.space12

            Repeater {
                model: root._choiceList

                Item {
                    id: choiceItem

                    required property var modelData
                    readonly property string choiceId: modelData ? String(modelData.id ?? "") : ""
                    readonly property string choiceLabel: modelData ? String(modelData.label ?? "") : ""
                    readonly property var optionList: root._choiceOptions(modelData)
                    readonly property bool isMenu: optionList.length > 0
                    readonly property int selectedIndex: root._choiceOptionIndex(modelData)
                    readonly property string selectedOptionText: isMenu && selectedIndex >= 0 && selectedIndex < optionList.length ? optionList[selectedIndex].label : ""

                    width: Math.min(choicesFlow.width, isMenu ? menuChoice.width : toggleChoice.width)
                    height: Math.max(Metrics.targetMin, Metrics.controlHeight)

                    Row {
                        id: menuChoice

                        visible: choiceItem.isMenu
                        width: Math.min(choicesFlow.width, implicitWidth)
                        height: parent.height
                        spacing: Metrics.space8

                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            width: Math.min(implicitWidth, root._choiceLabelMaxWidth, Math.max(0, choicesFlow.width - choiceButton.width - menuChoice.spacing))
                            elide: Text.ElideRight
                            textFormat: Text.PlainText
                            text: choiceItem.choiceLabel
                            color: Theme.muted
                            font.family: Metrics.fontUi
                            font.pixelSize: Metrics.textBody
                            font.weight: Metrics.weightBody
                        }

                        T.AbstractButton {
                            id: choiceButton

                            Keys.forwardTo: HeldKeys

                            function _toggle(): void {
                                if (choicePopup.visible)
                                    choicePopup.close();
                                else
                                    choicePopup.open();
                            }

                            objectName: choiceItem.choiceId !== "" ? ("choiceMenu_" + choiceItem.choiceId) : ""
                            anchors.verticalCenter: parent.verticalCenter
                            width: Math.min(root._choiceMenuMaxWidth, Math.max(120, choiceTextMetrics.advanceWidth + Metrics.space12 + Metrics.space6 + Metrics.iconSmall + Metrics.space10 + Metrics.space12))
                            implicitHeight: Math.max(Metrics.targetMin, Metrics.controlHeight)
                            hoverEnabled: true
                            text: choiceItem.selectedOptionText
                            onClicked: _toggle()
                            Keys.onReturnPressed: _toggle()
                            Keys.onEnterPressed: _toggle()
                            Keys.onDownPressed: if (!choicePopup.visible)
                                choicePopup.open()

                            Accessible.role: Accessible.ComboBox
                            Accessible.name: choiceItem.choiceLabel

                            TextMetrics {
                                id: choiceTextMetrics

                                font.family: Metrics.fontUi
                                font.pixelSize: Metrics.textBody
                                font.weight: Metrics.weightStrong
                                text: choiceButton.text
                            }

                            background: Rectangle {
                                implicitHeight: Metrics.controlHeight
                                radius: Metrics.radiusControl - 1
                                color: (choiceButton.enabled && choiceButton.hovered) || choicePopup.visible ? Theme.track : Theme.field

                                Behavior on color {
                                    Tint {}
                                }

                                FocusRing {
                                    target: choiceButton
                                    around: parent.radius
                                }
                            }

                            contentItem: Item {
                                Text {
                                    anchors.left: parent.left
                                    anchors.leftMargin: Metrics.space12
                                    anchors.right: choiceChevron.left
                                    anchors.rightMargin: Metrics.space6
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: choiceButton.text
                                    textFormat: Text.PlainText
                                    elide: Text.ElideRight
                                    color: Theme.text
                                    font.family: Metrics.fontUi
                                    font.pixelSize: Metrics.textBody
                                    font.weight: Metrics.weightStrong
                                }

                                Icon {
                                    id: choiceChevron

                                    anchors.right: parent.right
                                    anchors.rightMargin: Metrics.space10
                                    anchors.verticalCenter: parent.verticalCenter
                                    name: "chevronDown"
                                    size: Metrics.iconSmall
                                    color: Theme.muted
                                    rotation: choicePopup.visible ? 180 : 0

                                    Behavior on rotation {
                                        FlowSpring {}
                                    }
                                }
                            }

                            ListPopup {
                                id: choicePopup

                                objectName: choiceItem.choiceId !== "" ? ("choicePopup_" + choiceItem.choiceId) : ""
                                y: -implicitHeight - Metrics.space6
                                width: Math.max(choiceButton.width, implicitWidth)
                                model: choiceItem.optionList.map((entry, idx) => ({
                                            "text": entry.label,
                                            "checked": idx === choiceItem.selectedIndex
                                        }))
                                current: choiceItem.selectedIndex
                                onAboutToShow: current = choiceItem.selectedIndex
                                onPicked: index => {
                                    choicePopup.close();
                                    const picked = choiceItem.optionList[index];
                                    if (picked !== undefined)
                                        root._setChoice(choiceItem.choiceId, picked.id);
                                }
                            }
                        }
                    }

                    T.CheckBox {
                        id: toggleChoice

                        Keys.forwardTo: HeldKeys

                        objectName: !choiceItem.isMenu && choiceItem.choiceId !== "" ? ("choiceCheck_" + choiceItem.choiceId) : ""
                        visible: !choiceItem.isMenu
                        anchors.verticalCenter: parent.verticalCenter
                        width: Math.min(implicitWidth, choicesFlow.width)
                        implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
                        implicitHeight: Math.max(Metrics.targetMin, implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding, implicitIndicatorHeight + topPadding + bottomPadding)
                        padding: 0
                        spacing: Metrics.space10
                        hoverEnabled: true
                        text: choiceItem.choiceLabel
                        checked: root._choiceBool(choiceItem.modelData)
                        onToggled: root._setChoice(choiceItem.choiceId, checked ? "true" : "false")

                        opacity: Theme.disabledOpacity(toggleChoice)

                        font.family: Metrics.fontUi
                        font.pixelSize: Metrics.textBody
                        font.weight: Metrics.weightBody

                        Accessible.role: Accessible.CheckBox
                        Accessible.name: text

                        indicator: Rectangle {
                            implicitWidth: 22
                            implicitHeight: 22
                            x: toggleChoice.leftPadding
                            y: toggleChoice.topPadding + (toggleChoice.availableHeight - height) / 2
                            radius: Metrics.radiusInner + 1
                            color: toggleChoice.checked ? Theme.accent : Theme.track
                            // The track is almost the color of the ground, so the edge shows an empty box.
                            border.width: Metrics.markEdge
                            border.color: toggleChoice.checked ? Theme.accent : Theme.muted
                            scale: toggleChoice.down ? Metrics.pressScaleSmall : 1

                            Behavior on color {
                                Tint {}
                            }
                            Behavior on border.color {
                                Tint {}
                            }
                            Behavior on scale {
                                SnapSpring {
                                    epsilon: 0.002
                                }
                            }

                            Rectangle {
                                anchors.fill: parent
                                radius: parent.radius
                                color: toggleChoice.enabled && toggleChoice.hovered ? Theme.hover : "transparent"

                                Behavior on color {
                                    Tint {}
                                }
                            }

                            Icon {
                                anchors.centerIn: parent
                                name: "check"
                                size: Metrics.iconSmall
                                color: Theme.ink
                                opacity: toggleChoice.checked ? 1 : 0
                                scale: toggleChoice.checked ? 1 : 0.4

                                Behavior on opacity {
                                    Fade {}
                                }
                                Behavior on scale {
                                    FlowSpring {
                                        epsilon: 0.002
                                    }
                                }
                            }

                            FocusRing {
                                target: toggleChoice
                                around: parent.radius
                            }
                        }

                        contentItem: Text {
                            leftPadding: toggleChoice.indicator ? toggleChoice.indicator.width + toggleChoice.spacing : 0
                            text: toggleChoice.text
                            textFormat: Text.PlainText
                            font: toggleChoice.font
                            color: Theme.text
                            elide: Text.ElideRight
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                }
            }
        }

        Rectangle {
            objectName: "choicesDivider"
            width: parent.width
            height: Metrics.lineWidth
            visible: root._choiceList.length > 0
            color: Theme.line
        }

        // Footer: file name field in save mode, filter dropdown, SaveFiles summary, Cancel and primary action.
        Item {
            id: footer

            width: parent.width
            height: root._saving ? Metrics.fieldHeight : Math.max(Metrics.targetMin, Metrics.controlHeight)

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

                Keys.forwardTo: HeldKeys

                function _toggle(): void {
                    if (filterPopup.visible)
                        filterPopup.close();
                    else
                        filterPopup.open();
                }

                objectName: "filterButton"
                anchors.left: root._saving ? undefined : parent.left
                anchors.right: root._saving ? answers.left : undefined
                anchors.rightMargin: root._saving ? Metrics.gap : 0
                anchors.verticalCenter: parent.verticalCenter
                visible: !root._folderMode && !root._savingFiles && root._filterList.length > 0
                width: Math.min(root._filterWidth, Math.max(120, Math.floor(parent.width * 0.35)))
                implicitHeight: Math.max(Metrics.targetMin, Metrics.controlHeight)
                hoverEnabled: true
                text: root._activeFilterText
                onClicked: _toggle()
                Keys.onReturnPressed: _toggle()
                Keys.onEnterPressed: _toggle()
                Keys.onDownPressed: if (!filterPopup.visible)
                    filterPopup.open()

                Accessible.role: Accessible.ComboBox
                Accessible.name: qsTr("File type")

                background: Rectangle {
                    implicitHeight: Metrics.controlHeight
                    radius: Metrics.radiusControl - 1
                    color: (filterButton.enabled && filterButton.hovered) || filterPopup.visible ? Theme.track : Theme.field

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
                id: saveFilesSummary

                objectName: "saveFilesSummary"
                anchors.left: parent.left
                anchors.right: answers.left
                anchors.rightMargin: Metrics.gap
                anchors.verticalCenter: parent.verticalCenter
                visible: root._savingFiles && root._saveFileList.length > 0
                spacing: Metrics.space8

                Chip {
                    id: saveCountChip

                    objectName: "saveCountChip"
                    anchors.verticalCenter: parent.verticalCenter
                    text: root._saveFileList.length === 1 ? qsTr("1 file") : qsTr("%n files", "", root._saveFileList.length)
                    tone: "neutral"
                }

                Text {
                    objectName: "saveFilesNames"
                    anchors.verticalCenter: parent.verticalCenter
                    width: Math.max(0, parent.width - saveCountChip.width - parent.spacing)
                    elide: Text.ElideRight
                    textFormat: Text.PlainText
                    text: root._saveFileList.join(", ")
                    color: Theme.muted
                    font.family: Metrics.fontMono
                    font.pixelSize: Metrics.textLabel
                    font.weight: Metrics.weightBody
                    // It can show the name of a file. The ligatures of the font show "--" as one dash.
                    font.features: {
                        "liga": 0,
                        "calt": 0
                    }
                }
            }

            Row {
                id: answers

                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                spacing: Metrics.gap

                AnswerButton {
                    id: cancelButton

                    objectName: "cancelButton"
                    flat: true
                    text: qsTr("Cancel")
                    onTaken: root.cancelled()
                }

                AnswerButton {
                    id: acceptButton

                    objectName: "acceptButton"
                    highlighted: true
                    enabled: root._acceptable
                    text: root._acceptText
                    onTaken: root._accept()
                }
            }
        }
    }
}

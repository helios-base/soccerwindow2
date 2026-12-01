# Formation Editor

[日本語](formation-editor.md) | English

This document describes how to use the formation editor of soccerwindow2.
The formation editor makes a formation, the positions of the 11 players for each position of the ball,
by moving the players on the field.

- [Overview](#overview)
  - [Paired Players](#paired-players)
- [Starting](#starting)
- [The Window](#the-window)
- [Operations on the Field](#operations-on-the-field)
- [Modes](#modes)
- [Editing the Data](#editing-the-data)
- [Editing the Roles](#editing-the-roles)
- [Undo and Redo](#undo-and-redo)
- [View](#view)
- [Files](#files)
  - [Files of the Revision History](#files-of-the-revision-history)
- [An Example of the Work](#an-example-of-the-work)
- [Keys and Mouse](#keys-and-mouse)
- [Troubleshooting](#troubleshooting)
- [Taking the Screenshots Again](#taking-the-screenshots-again)

The screens and the examples of this document show HELIOS-Base's `src/formations-dt/normal-formation.conf`.

## Overview

A formation gives the position of each of the 11 players for any position of the ball on the field.
The formation editor makes it from training data and a method.

- **Training data**: a data is a pair of a position of the ball and the positions of the 11 players for it.
  Up to 128 data can be kept. The ball positions of any two data must be 0.5 m or more apart.
- **Method (DelaunayTriangulation)**: the ball positions of the data are the vertices of a Delaunay triangulation.
  For a position of the ball, the positions of the three data of the triangle containing it are interpolated linearly by the position of the ball.
  Outside the triangles, the positions of the nearest data are used as they are.
- **Roles**: for each player, a name, a type (G, DF, MF, FW), a side (C, L, R), and a paired number.
  The paired number links two players who move symmetrically (see [Paired Players](#paired-players)).

The editor handles three kinds of files.

| File | Contents |
|---|---|
| Formation file (`.conf`) | The method, the roles, and the training data. Saved in the JSON format |
| Training data file (`.dat`) | The training data only (JSON) |
| Background formation (`.conf`) | Another formation drawn under the edited one to compare. It is not edited |

### Paired Players

A formation is usually made symmetric about the center line along the length of the field (y = 0).
Two players who move symmetrically on the left and the right are "paired players", linked by the paired number (Pair) of their roles.

- E.g. in `normal-formation.conf`, the players 2 and 3 (CenterBack), 4 and 5 (SideBack), 7 and 8 (OffensiveHalf), and 9 and 10 (SideForward) are paired.
  The players 1 (Goalie), 6 (DefensiveHalf), and 11 (CenterForward) have no pair, and are on the center (C).
- One of two paired players is on the left (L, negative y), and the other is on the right (R, positive y).
- In a formation made symmetric, if the player 2 is at (a, b) when the ball is at (x, y), the player 3 is at (a, −b) when the ball is at (x, −y).
  A player with no pair takes its own position reversed (y to −y).

With this relation, making one side makes the other side.

- Pair Mode: moving a player while the ball is on the center line moves its paired player to the reversed position.
  Adding a data also adds the reversed data (see [Modes](#modes)).
- ReverseY: reverses the ball and the players on the field.

The colors of the players on the field show this distinction.
The players with a pair on the right side (R) (3, 5, 8, and 10 in `normal-formation.conf`) are drawn **green**,
and the others (the players on the left side and the players with no pair on the center) **gold**.
Each green player is paired with a gold player, and takes its reversed position.

## Starting

"Editor > Formation Editor" (Ctrl+Alt+F) of the main window shows the window of the formation editor.
Choosing it again hides the window.
The data being edited are kept while the window is hidden, and hiding it does not ask to save.
Close (Ctrl+W) of the window closes it, and asks to save if there are changes (see [Files](#files)).

While the window of the editor is shown, the field of the main window is in the edit mode,
and the mouse operates the editor (see [Operations on the Field](#operations-on-the-field)).

Files given on the command line show the window of the editor at the start.

```
soccerwindow2 --fedit-conf normal-formation.conf
```

| Option | Contents |
|---|---|
| `--fedit-conf FILE` | The formation file to open |
| `--fedit-data FILE` | The training data file to open (opened after the formation file) |
| `--fedit-back FILE` | The background formation file to open |
| `--fedit-opacity VALUE` | The opacity of the drawing of the editor (0.0 to 1.0; 0.7 by default) |

`.conf` files given without an option are opened as the formation (the first one) and the background formation (the second one).

## The Window

![The window of the formation editor](images/formation-editor-window.png)

From the top, the window of the editor has the menus (File, Edit, View), the tool bar,
the panel on the left, the data list on the right, and the status bar at the bottom.
The panel and the data list are disabled until a formation is opened or created.

### Tool Bar

![The tool bar](images/formation-editor-toolbar.png)

From the left:

| Item | Contents |
|---|---|
| Save formation | Saves the formation |
| Ball Sync Move | Turns the mode on or off (see [Modes](#modes)) |
| Player Auto Move | Turns the mode on or off |
| Data Auto Select | Turns the mode on or off |
| Pair Mode | Turns the mode on or off |
| Snap | Turns the mode on or off |
| Number (0.5) | The grid size of Snap (0.1 to 2.0 m) |
| ReverseY | Reverses the ball and the players on the field in y |
| Insert Data | Inserts the state of the field before the selected data |
| Add Data | Adds the state of the field after the last data |
| Replace Data | Replaces the selected data by the state of the field |
| Delete Data (× on the right) | Deletes the selected data |
| Number (right end) | The number of the selected data, counted from 1; 0 means "not selected" |

### Panel

The panel shows and edits, for each player, the paired number (Pair), the type (Type), the side (Side),
the name (Role Name), and the position on the field (X, Y).
"Method Name" at the top is the method, and "Ball" is the position of the ball on the field.
The buttons Apply, Reset and Close at the bottom are described in [Editing the Roles](#editing-the-roles).

### Data List

The data list shows the training data, one data in a row.

- **Index**: the number of the data, counted from 0 (the number of the tool bar is counted from 1, so they differ by one).
- **X, Y**: the position of the ball of the data.
- Opening a row by the arrow on its left (or by a double click on the Index column) shows the positions of the 11 players in the rows p1 to p11.
- Selecting a row selects the data (see [Editing the Data](#editing-the-data)).

### Field

![The field](images/formation-editor-field.png)

While the window of the editor is shown, the field of the main window shows:

![The field around the ball, zoomed in](images/formation-editor-field-detail.png)

- **Players**: circles with their numbers. A player on the right side (R) with a pair is green, and the others are gold (see [Paired Players](#paired-players)).
- **Ball**: a gray circle.
- **Triangulation**: red lines. The red numbers at the vertices are the numbers of the data (counted from 0).
- **Selected data**: a yellow square at the position of its ball.
- **Triangle containing the ball**: filled with dark green, with its centroid as a small red dot.
  The positions of the players are interpolated from the three data of this triangle.

The ball and the players of the game log or the monitor are also drawn under them.
"View" switches what is drawn (see [View](#view)).

## Operations on the Field

While the window of the editor is shown, the field of the main window takes these operations.

| Operation | Contents |
|---|---|
| Drag with the left button | Moves the ball or a player. The one within 1.5 m of the pressed point is selected (the nearer one if both are), and it moves with the drag. Pressing does not move it, and a click without a move changes nothing |
| Click with the right button | Moves the ball to the point |
| Ctrl + drag with the left button | Moves the view (a plain drag does not move the view in the edit mode) |
| Ctrl+Z, Ctrl+Shift+Z | Undo and Redo (see [Undo and Redo](#undo-and-redo)). They also work in the main window |

The positions are rounded to 0.01 m and kept in a little more than the field (±54.5 in x, ±36 in y).
Snap, Pair Mode, Data Auto Select and Player Auto Move also work if they are on (see [Modes](#modes)).
The positions on the panel follow the drag.

## Modes

The modes are turned on or off by the tool bar and the "Edit" menu.
They are saved in `~/.soccerwindow2` and used at the next start.

| Mode | Default | Contents |
|---|---|---|
| Ball Sync Move | Off | Moves the ball of the editor to the ball of the game log or the monitor shown in the main window |
| Player Auto Move | On | Moving the ball places the players at the positions of the formation. Selecting a data places the players at its positions |
| Data Auto Select | On | Moving the ball near the ball of a data selects the data, and moves the ball to its position |
| Pair Mode | On | Treats the paired players and the reversed data symmetrically |
| Snap | On | Rounds the positions moved to multiples of the grid size |

- **Ball Sync Move**: the ball of the editor is moved to the ball of the log whenever the field is drawn,
  so the ball moved by hand goes back at once. It works also while the window of the editor is hidden.
  After undo, the ball still follows the log. These moves are not recorded for undo.
- **Player Auto Move**: when it is off, the players do not move with the ball, and selecting a data moves only the ball to its position.
- **Data Auto Select**: "near" is within the grid size (up to 1.0 m) when Snap is on, and the same position when Snap is off.
  If the y of the ball is that near to 0, it is set to 0. If no data is near, the selected data does not change.
- **Pair Mode**:
  - On the field, while the ball is on the center line (|y| < 0.5), moving a player moves its paired player to (x, −y).
  - Add Data and Insert Data also add the data reversed in y (the y of the ball reversed, and the paired players exchanged)
    when the ball is off the center line (|y| ≥ 0.5).
  - Replace Data and editing the coordinates in the data list also replace the data paired with the original one
    (the data at the position of the original ball reversed in y) by the reversed data, when the new ball is off the center line (|y| ≥ 0.5).
    If there is no such data, the reversed data is added.
  - If the reversed data cannot be added (e.g. "Too near data"), the whole operation is cancelled.
- **Snap**: rounds the positions of the ball moved by a drag or the right button, and of a player dragged,
  to multiples of the grid size (the number on the tool bar).

## Editing the Data

### Selecting a Data

Selecting a row of the data list, or changing the number of the tool bar, selects the data.
If Player Auto Move is on, the ball and the players on the field are set to the positions of the data.
Selecting a data is not recorded for undo.

### Adding, Inserting, Replacing and Deleting a Data

The positions of the ball and the players on the field (the state of the field) are added to the training data, or replace a data.
The model is trained again after each operation.

| Operation | Contents |
|---|---|
| Add Data | Adds the state of the field after the last data, and selects it. When Pair Mode also adds the reversed data, the reversed data, added last, is selected, and the field shows it |
| Insert Data | Inserts the state of the field before the selected data (at the top if no data is selected). The inserted data takes the number of the selected one. The reversed data is inserted next to it |
| Replace Data | Replaces the selected data by the state of the field. "Invalid index" if no data is selected |
| Delete Data | Deletes the selected data without asking (undo puts it back). "No selected data." if no data is selected |

If the ball of the new data is less than 0.5 m from the ball of another data, the operation fails with "Too near data",
and with "Too many data" if there are 128 data. Nothing is changed then.

### Changing the Order

The order of the data is their order in the file and their numbers.

- Drag a row of the data list, and drop it where the drop indicator shows.
- Right-click a row of the data list, choose "Change Index", and enter the new number (counted from 1).

### Editing the Coordinates in the Data List

A double click on the X or Y column of the data list edits the value.
A data row edits the position of the ball, and the rows p1 to p11 edit the position of that player.
Pair Mode also replaces the reversed data.
Right-clicking a row and choosing "Delete" deletes the data.

### Fit Model

"Edit > Fit Model" trains the model again, and places the players on the field at the positions of the formation.
It does not change the data, and is not recorded for undo.

## Editing the Roles

The panel edits the roles of the players, and Apply applies them.

| Field | Contents |
|---|---|
| Pair | The paired number. 0 is no pair, and 1 to 11 is the number of the paired player. The pairs refer to each other. −1 is a value of old files; if the other player refers to this player, it is read as referring to each other |
| Type | The type: G (goalie), DF, MF, FW |
| Side | The side: C (center), L (left, negative y), R (right, positive y) |
| Role Name | The name, used by the team's program to choose the role of the player |
| X, Y | The position of the player on the field |

- **Apply**: checks the consistency below, then applies the roles and the positions of the ball and the players on the panel at once
  (one step "Apply" of undo).
  - Pair is an integer, and not the player's own number.
  - If Pair is 1 to 11, the Pair of the paired player refers to this player, the Side of this player is not C, and the two Sides differ.
  - Role Name is not empty.
  - If they are not consistent, "Inconsistency detected." is shown, and nothing is changed.
  - The paired numbers of the 11 players are set at once, so pairs can be exchanged (e.g. from 2-3 and 4-5 to 2-4 and 3-5).
- The positions change **only the state of the field**, not the training data.
  To keep them in the data, use Add Data or Replace Data after Apply.
- **Reset**: sets the panel back to the current roles and the state of the field (discards the changes not applied).
- **Close**: closes the window of the editor (asks to save if there are changes).

## Undo and Redo

"Edit > Undo" (Ctrl+Z) and "Edit > Redo" (Ctrl+Shift+Z) undo and redo the operations.
The items show the name of the operation to undo next (e.g. "Undo Add Data").

| Name | Operation |
|---|---|
| Add Data, Insert Data, Replace Data, Delete Data | Adding, inserting, replacing and deleting a data |
| Change Data Index | Changing the order of the data |
| Edit Ball, Edit Player N | Editing the coordinates in the data list |
| Open Training Data | Opening training data |
| Apply | Apply of the panel |
| Move Player N | Dragging a player on the field (one drag is one step) |
| Move Ball | Dragging the ball on the field, and moving it by the right button |
| ReverseY | ReverseY |

- Undo puts back not only the data and the roles, but also the ball and the players on the field and the selected data, as they were before the operation.
- **Consecutive moves of the ball are one step.** However many times the ball is moved to see the positions of the formation,
  one undo puts back the state before the first move, including the players arranged by hand.
  Another operation between the moves starts a new step for the next move of the ball.
  Moving the ball back to the state where it started leaves no step.
- An operation that changes nothing (a failed operation, a click without a move, etc.) is no step.
- These are not recorded: Fit Model, moving the ball by Ball Sync Move, selecting a data,
  switching the view and the modes, and opening a background formation.
- Up to 100 steps are kept. New formation, Open formation and Clear All clear the history.
- The keys also work in the main window while the window of the editor is shown
  (Ctrl+Z right after moving on the field puts it back).
  A text field or a spin box with the focus keeps the keys for its own undo.
  Undo and Redo cannot be used while the window of the editor is hidden.
- Undo and Redo are refused while dragging on the field and while editing a value in the data list (the status bar tells it).
- After undoing back to the state saved, closing does not ask to save.

## View

The "View" menu switches what is drawn on the field, and what is shown in the window.
These are not saved, and are reset at every start, except Revision History.

| Item | Default | Contents |
|---|---|---|
| Tool Bar | On | The tool bar |
| Revision History | Off | The dock of the revision history on the right of the window. Whether it is shown is saved |
| Show Index | On | The numbers of the data at the vertices of the triangulation |
| Background Data | On | The background formation |
| Show Triangulation | On | The triangulation and the triangle containing the ball. When it is off, small marks are drawn at the positions of the balls of the data |
| Show Circumcircle | Off | The circumcircle of the triangle containing the ball (only when Show Triangulation is on) |
| Show Free Kick Circle | Off | A circle of radius 9.15 m around the ball |
| Show Shoot Lines | Off | The lines of shots from the ball to the left goal (negative x), and the reach of the ball |
| Show Goalie Movable Area | Off | The areas that the player 1 reaches in each number of cycles |

The background formation is drawn with blue lines of the triangulation and small circles of the players with gray edges.
A revision compared by Compare of the revision history is drawn apart from the background, over it and under the formation edited,
with orange lines of the triangulation and circles of the players with orange edges only.
`--fedit-opacity` changes the opacity of the drawing of the editor.

## Files

| Item | Key | Contents |
|---|---|---|
| New formation | Ctrl+N | Creates a new formation. Choose the method (DelaunayTriangulation). It starts with the default roles and one data with the ball at the center. It is regarded as changed until it is saved |
| Clear All | | Discards all the data, the background formation, and the history |
| Open formation | Ctrl+O | Opens a formation file. Old formats can also be read besides the current JSON format. The background formation is removed |
| Open training data | Ctrl+Alt+O | Opens a training data file, and replaces all the training data (undo puts them back) |
| Open background formation | Ctrl+Shift+O | Opens a background formation (open a formation first) |
| Close background formation | | Removes the background formation (not the revision compared by Compare of the revision history) |
| Save formation | Ctrl+S | Saves the formation. The same as Save formation as... if it has no file |
| Save formation as... | | Saves the formation with a name (`.conf` is added) |
| Save training data as... | | Saves the training data (`.dat` is added) |
| Close | Ctrl+W | Closes the window of the editor |

- **Format**: the formation is always saved in the JSON format. `version` has the date and time of saving (`YYYYmmdd-HHMMSS`).
- **Revision history**: saving a formation with changed contents records a copy of the file saved and a memo as a revision
  in the hidden directory `.formation-history/<file name>/` next to the `.conf` (independently of Git).
  Saving shows a dialog to write the memo with the summary of the changes (it can be empty; Cancel cancels the save).
  A save without a change of the contents (only `version` changes) shows no dialog and records no revision.
  The contents changed outside the editor are kept as a revision before they are overwritten.
  The old automatic backup (copies named `<file>_<date and time>`) is no longer made. Training data files are not recorded.
  The list of the revisions, changing the memos, adding notes, grouping the changes again, comparing and restoring revisions,
  deleting and exporting revisions, and importing the old automatic backups are done in the dock of View > Revision History.
  The background formation and the revision compared are shown in the status bar and the title of the window.
  See [Files of the Revision History](#files-of-the-revision-history) to read the files.
- **Asking to save**: if the training data or the roles differ from those opened or saved,
  New formation, Clear All, Open formation, Close, and quitting soccerwindow2 ask "Data is changed. Save?".
  - Yes: saves, then continues. If the file dialog of saving or the memo dialog is cancelled, it is the same as Cancel.
  - No: continues without saving.
  - Cancel: stops the operation.
  - A difference only in the state of the field is not regarded as a change.

### Files of the Revision History

The revision history is kept as text files in a directory next to the formation file.
They can be read without soccerwindow2, with a text editor, `diff`, `jq`, and so on.

For example, the history of `formations-dt/normal-formation.conf` is kept as follows.

```
formations-dt/
  normal-formation.conf
  .formation-history/
    normal-formation.conf/
      20261130T020000Z-91ab22cd.conf
      20261130T020000Z-91ab22cd.json
      20261130T033456Z-3f9a2c7e.conf
      20261130T033456Z-3f9a2c7e.json
      20261130T033456Z-3f9a2c7e.note-20261201T090000Z-0a1b2c3d.json
```

- **Revision ID** (`20261130T033456Z-3f9a2c7e`): the time recorded (in UTC, to the second) and 8 random hexadecimal digits.
  The order of the file names is the order of the records.
  Thanks to the random digits, the files of the histories of several people can be put together without the same names.
- **`<ID>.conf`**: a copy of the formation file of the revision as it is.
  Two revisions can be compared by `diff`, or by opening one as the background with Open background formation.
- **`<ID>.json`**: the information of the revision. For example:

```json
{
    "author": "user",
    "conf_version": "20261130-123456",
    "contents_hash": "c1:50d858e0985ecc7f60418aaf0cc5ab587f42c2570a884095a9e8ccacd0f6545c",
    "continues": false,
    "created_at": "2026-11-30T03:34:56.789Z",
    "file": "normal-formation.conf",
    "id": "20261130T033456Z-3f9a2c7e",
    "kind": "save",
    "memo": "Lower the defense line when the ball is in our half",
    "method": "DelaunayTriangulation",
    "parent": "20261130T020000Z-91ab22cd",
    "schema_version": 1,
    "summary": {
        "against": "20261130T020000Z-91ab22cd",
        "text": "Data 32: 5 changed"
    }
}
```

| Key | Contents |
|---|---|
| `id` | The revision ID. The same as the file name |
| `kind` | The kind of the revision. `save`: a save of the editor. `external`: the contents changed outside the editor (by Git, by hand, etc.), recorded when a file with a history is opened, or before they are overwritten by a save. `imported`: imported from an old automatic backup (`<file>_<date and time>`) |
| `created_at` | The time recorded (in UTC, to the millisecond) |
| `author` | Who recorded it (the login name) |
| `file` | The name of the formation file |
| `conf_version` | `version` of the formation file (the local date and time of the save). Comparing it with `version` of a `.conf` in Git tells which revision it is |
| `method` | The method of the formation |
| `contents_hash` | The hash of the contents (the method, the roles, and the training data). It does not include `version`, so revisions of the same contents have the same value. It starts with `raw:` for a file that could not be read as a formation |
| `parent` | The ID of the parent revision: the revision of the contents on the disk that this revision overwrote. Empty for the first revision |
| `summary` | The summary of the changes (`text`) from the parent revision (`against`). The numbers are the data added (`+`), removed (`-`), with players moved (`changed`), reordered (`moved`), and with only the ball moved (`ball moved`). The changes of the roles show the name (`name`), the type (`type`), the side (`side`), and the pair (`pair`) before and after, for each number |
| `memo` | The memo written at the save |
| `memo_updated_at` | The time the memo was changed later (only if it was changed) |
| `continues` | `true` if it belongs to the same "change" as the parent revision (Continue the change of the previous revision at the save). Merge with Previous and Split Here of Revision History rewrite only this key |
| `origin` | For Save As, the file saved as this file (`file`, relative to this directory) and its revision (`revision`). Only for Save As |
| `restored_from` | The ID of the revision restored by Restore of the revision history before the save. Only for the first save after the restore (not written if the restore was undone) |
| `source` | The name of the backup file imported. Only for `imported` revisions. It is used not to import the same backup twice |
| `schema_version` | The version of the schema of this JSON file itself (its keys and their meanings), `1` now. It is not the format of the formation file, nor `version` of the `.conf`. A future soccerwindow2 raises it when it changes the schema, so that a reader can tell which schema a file follows |

- **`<revision ID>.note-<note ID>.json`**: a note added to a revision later (Add Note... of Revision History), e.g. the effect found by games.
  Each note is a separate file, so notes added to the same revision by several people do not conflict in Git. For example:

```json
{
    "author": "user",
    "created_at": "2026-12-01T09:00:00.000Z",
    "id": "20261201T090000Z-0a1b2c3d",
    "revision": "20261130T033456Z-3f9a2c7e",
    "schema_version": 1,
    "text": "Fewer goals from the right side in 3 games against YuShan2026",
    "updated_at": "2026-12-01T10:15:00.000Z"
}
```

| Key | Contents |
|---|---|
| `id` | The note ID, of the same form as the revision ID |
| `revision` | The ID of the revision the note was added to |
| `author` | Who added it (the login name) |
| `created_at` | The time added (in UTC, to the millisecond) |
| `updated_at` | The time it was changed later (only if it was changed) |
| `text` | The text of the note |
| `schema_version` | The same as that of the information of a revision |

Following the revisions:

- **Order of the records**: the order of the file names (the revision IDs) or of `created_at`.
  The order of the revisions recorded at the same time (e.g. an external revision and the save after it) is shown by `parent`.
- **Previous contents**: the `parent` revision. An `external` revision between them shows that the contents were changed outside the editor
  (e.g. a file opened after `git pull` or `git checkout`).
- **Changes**: a revision with `continues` of `false` (or without a parent) and its children with `continues` of `true`, followed one by one,
  make one change. The memo of the change is the memos of its revisions joined in order.
- **List**: with `jq`, the revisions can be listed as follows (`????????T??????Z-????????.json` matches only the information of the revisions).

  ```
  cd formations-dt/.formation-history/normal-formation.conf
  jq -r '[.id, .kind, .parent, .summary.text, .memo] | @tsv' ????????T??????Z-????????.json
  ```

- **Notes**: the notes can be listed with the IDs of their revisions as follows.

  ```
  jq -r '[.revision, .created_at, .text] | @tsv' *.note-*.json
  ```

Broken JSON, a file without its pair (`.conf` or `.json` missing), a file whose `id` differs from its name, and a note without its revision
are not used as revisions or notes.
Unknown files are ignored. The memo can be changed by hand, but a revision whose JSON is broken is no longer used.

## An Example of the Work

An example of modifying HELIOS-Base's `normal-formation.conf`.

1. Open the formation.
   ```
   soccerwindow2 --fedit-conf helios-base/src/formations-dt/normal-formation.conf
   ```
2. Check that Player Auto Move and Data Auto Select are on (the defaults).
3. Right-click here and there on the field to see the positions of the players for each position of the ball.
   Ctrl+Z puts it back to where you started.
4. To modify the positions of a data, select the data in the data list (or move the ball to the position of its ball),
   drag the players, then press Replace Data.
5. To add a new data, place the ball 0.5 m or more away from the other data, arrange the players, then press Add Data.
   If the ball is off the center line, Pair Mode also adds the reversed data.
6. Save formation (Ctrl+S) saves it, and the memo dialog takes the intent of the change. The previous contents are kept in the revision history.

## Keys and Mouse

| Key / operation | Contents |
|---|---|
| Ctrl+Alt+F (main window) | Shows or hides the window of the editor |
| Ctrl+N | New formation |
| Ctrl+O | Open formation |
| Ctrl+Alt+O | Open training data |
| Ctrl+Shift+O | Open background formation |
| Ctrl+S | Save formation |
| Ctrl+W | Close |
| Ctrl+Z | Undo (also in the main window while the editor is shown) |
| Ctrl+Shift+Z | Redo (the same) |
| Drag with the left button on the field | Moves the ball or a player |
| Click with the right button on the field | Moves the ball |
| Ctrl + drag with the left button on the field | Moves the view |
| Double click on X or Y of the data list | Edits the coordinate |
| Drag of a row of the data list | Changes the order of the data |
| Right click on a row of the data list | Change Index, Delete |

The keys of Undo and Redo are the standard keys of the platform (Ctrl+Z and Ctrl+Shift+Z on Linux).

## Troubleshooting

### Messages

| Message | Cause and remedy |
|---|---|
| Too near data | The ball of the new data is less than 0.5 m from the ball of another data. Pair Mode also checks the reversed data. Move the ball away, or replace the near data |
| Too many data | There are 128 data. Reduce the data |
| Invalid index | Replace Data with no data selected |
| No selected data. | Delete Data with no data selected |
| Inconsistency detected. | Apply with inconsistent roles (see [Editing the Roles](#editing-the-roles)). Check the Pair and Side of the paired player, and empty Role Names |
| Illegal paired numbers | Apply with a Pair out of −1 to 11 (e.g. 12) |
| No formation. | Training data opened before opening a formation |
| Tried to open a background formation. But no foreground data yet. | A background formation opened before opening a formation |
| Failed to open the file. / Failed to create a formation. | The file cannot be read as a formation. The reason is printed on the terminal where soccerwindow2 was started |
| Data is changed. Save? | There are changes not saved (see [Files](#files)) |

### Paired Numbers in Files

The paired numbers of a formation file are read as referring to each other.

- A file in which a player with the pair −1 comes after the player referring to it is also read with the pairs referring to each other.
  So Apply without any change right after opening it does not show "Inconsistency detected.".
- A file of the JSON format whose paired numbers do not refer to each other (and cannot be resolved by −1) cannot be opened.

### Frequent Questions

- **A player cannot be moved on the field**: check that the window of the editor is shown (the edit mode is only while it is shown),
  that the point pressed is within 1.5 m of the player, and that Ctrl is not pressed.
- **The ball moves by itself, or goes back after it is moved by hand**: Ball Sync Move is on.
- **The players move with the ball, or change when a data is selected**: Player Auto Move is on.
- **Ctrl+Z does not work**: a text field has the focus (it undoes the field), a value of the data list is being edited,
  a drag is in progress, or the window of the editor is hidden.
- **The numbers differ by one**: Index of the data list and the numbers on the field are counted from 0,
  and the number of the tool bar and "Change Index" are counted from 1.

## Taking the Screenshots Again

The images of this document (`docs/images/formation-editor-*.png`) are taken by `capture_formation_editor`.
They can be taken again in a CMake build directory (e.g. `build`):

```
build/test/capture_formation_editor helios-base/src/formations-dt/normal-formation.conf docs/images
```

It runs on the offscreen platform with a temporary home directory, as the tests do,
so it uses neither the display nor `~/.soccerwindow2`.

# Class Management System (CMS)

Simple command-line Class Management System written in C. Uses a text file database with the format `ID|Name|Programme|Mark` per line.

Features implemented:
- OPEN <filename> — load a database file
- SHOW ALL [SORT BY ID|MARK] [ASC|DESC] — display records, optional sorting
- INSERT — interactive insert of new student (prevents duplicate IDs)
- QUERY <id> — find by ID
- UPDATE <id> — interactive update of a student
- DELETE <id> — delete by ID with confirmation
- SAVE [filename] — save to file (defaults to opened file)
- STATS — total, average, highest/lowest with student names
- SHOW TOP <N> — team feature: display top N students by mark

File format: each record in a single line, fields separated by `|` (pipe). Example:

1001|Alice Johnson|Computer Science|85.50

Build & Run (Windows PowerShell):

gcc main.c cms.c -o cms.exe
.
\cms.exe

Then use commands, for example:
OPEN TeamX-CMS.txt
SHOW ALL SORT BY MARK DESC
INSERT
SAVE

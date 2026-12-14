# NEXUS Voice

Offline Russian speech recognition for the C application.

## Requirements

- Windows 10/11, Python 3.10 or newer.
- A working microphone.
- The Russian Vosk model `vosk-model-small-ru-0.22` (download separately; it is not committed to Git).

## Setup

From the repository root in PowerShell:

```powershell
py -3 -m venv .venv
.\.venv\Scripts\python.exe -m pip install --upgrade pip
.\.venv\Scripts\python.exe -m pip install -r voice\requirements.txt
New-Item -ItemType Directory -Force voice\model | Out-Null
```

Download the model archive from the official Vosk model page:
https://alphacephei.com/vosk/models

Extract its contents so this file exists:
`voice\model\am\final.mdl`

If the extracted folder has a versioned name, move its contents into `voice\model`.

## Run

Start NEXUS AI and enter `/voice`. The microphone remains active until one of these phrases is spoken:

- выключи голосовое управление
- останови прослушивание
- перестань слушать
- стоп голос

Recognized commands:
- системная информация
- покажи характеристики компьютера
- проверь ии
- заверши работу

The text menu remains available. The Python process communicates with C through JSON Lines on stdout. Diagnostics are sent as JSON too; no arbitrary shell command is accepted from speech.

## Add phrases

The SQLite database is created automatically at `voice\commands.db` on first launch. To add a phrase, use SQLite and insert its normalized text into the `commands` table, mapping it to one of:
`SYSTEM_INFO`, `START_AI`, `SHUTDOWN`, `VOICE_STOP`.

Normalization: lowercase, replace ё with е, remove punctuation, and collapse whitespace.

"""Offline Russian speech recognition for NEXUS AI.

The process emits one JSON object per recognized utterance on stdout.
Diagnostics are written to stderr so the C parent can safely parse stdout.
"""
from __future__ import annotations

import json
import os
import queue
import re
import sqlite3
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
VOICE_DIR = Path(__file__).resolve().parent
MODEL_DIR = Path(os.environ.get("NEXUS_VOSK_MODEL", VOICE_DIR / "model"))
DB_PATH = Path(os.environ.get("NEXUS_VOICE_DB", VOICE_DIR / "commands.db"))
SAMPLE_RATE = 16000

DEFAULT_COMMANDS = {
    "SYSTEM_INFO": [
        "системная информация", "покажи системную информацию",
        "открой системную информацию", "характеристики компьютера",
        "покажи характеристики компьютера",
    ],
    "START_AI": [
        "запусти проверку ии", "проверь ии", "проверить ollama",
        "запусти искусственный интеллект",
    ],
    "SHUTDOWN": [
        "заверши работу", "выход", "закрой программу", "выключи нексус",
    ],
    "VOICE_STOP": [
        "выключи голосовое управление", "останови прослушивание",
        "перестань слушать", "стоп голос",
    ],
}


def normalize(text: str) -> str:
    text = text.lower().replace("ё", "е")
    return re.sub(r"[^а-яa-z0-9 ]+", " ", text).strip()


def open_database() -> sqlite3.Connection:
    DB_PATH.parent.mkdir(parents=True, exist_ok=True)
    connection = sqlite3.connect(DB_PATH)
    connection.execute("""
        CREATE TABLE IF NOT EXISTS commands (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            phrase TEXT NOT NULL UNIQUE,
            command TEXT NOT NULL,
            enabled INTEGER NOT NULL DEFAULT 1
        )
    """)
    with connection:
        for command, phrases in DEFAULT_COMMANDS.items():
            for phrase in phrases:
                connection.execute(
                    "INSERT OR IGNORE INTO commands(phrase, command) VALUES (?, ?)",
                    (normalize(phrase), command),
                )
    return connection


def emit(payload: dict) -> None:
    print(json.dumps(payload, ensure_ascii=False), flush=True)


def main() -> int:
    try:
        from vosk import KaldiRecognizer, Model, SetLogLevel
        import sounddevice as sd
    except ImportError as exc:
        emit({"event": "error", "message": f"Missing Python package: {exc}"})
        return 2

    if not (MODEL_DIR / "am" / "final.mdl").exists():
        emit({
            "event": "error",
            "message": (
                f"Russian Vosk model not found: {MODEL_DIR}. "
                "Download vosk-model-small-ru-0.22 and extract it into voice/model."
            ),
        })
        return 3

    audio_queue: queue.Queue[bytes] = queue.Queue()
    connection = open_database()
    SetLogLevel(-1)

    try:
        model = Model(str(MODEL_DIR))
        recognizer = KaldiRecognizer(model, SAMPLE_RATE)

        def audio_callback(indata, frames, time_info, status):
            if status:
                print(f"Audio warning: {status}", file=sys.stderr)
            audio_queue.put(bytes(indata))

        emit({"event": "ready", "message": "Russian speech recognition is ready"})
        with sd.RawInputStream(
            samplerate=SAMPLE_RATE,
            blocksize=8000,
            dtype="int16",
            channels=1,
            callback=audio_callback,
        ):
            while True:
                audio = audio_queue.get()
                if not recognizer.AcceptWaveform(audio):
                    continue

                result = json.loads(recognizer.Result())
                phrase = normalize(result.get("text", ""))
                if not phrase:
                    continue

                row = connection.execute(
                    "SELECT command FROM commands WHERE phrase = ? AND enabled = 1",
                    (phrase,),
                ).fetchone()

                if row is None:
                    emit({"command": "UNKNOWN", "text": phrase})
                    continue

                command = row[0]
                emit({"command": command, "text": phrase})
                if command == "VOICE_STOP":
                    break
    except KeyboardInterrupt:
        emit({"event": "stopped"})
    except Exception as exc:
        emit({"event": "error", "message": str(exc)})
        return 4
    finally:
        connection.close()

    return 0


if __name__ == "__main__":
    raise SystemExit(main())

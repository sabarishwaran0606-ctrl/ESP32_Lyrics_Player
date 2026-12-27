"""Listen to a song or video and write a timed lyrics file (.lrc).

Examples:
  python make_lyrics.py song.mp3
  python make_lyrics.py song.mp3 --language ta
  python make_lyrics.py video.mp4 --language hi --model medium

Runs on your laptop. Internet is needed only the first time, to download
the speech model.
"""
import argparse
import os
import sys

MAX_CHARS = 38      # longer lines are split, so they fit the display
MAX_PAUSE = 1.2     # seconds of silence that start a new line
LONG_GAP = 3.0      # seconds of silence that clear the display


def stamp(t, left="[", right="]"):
    c = round(max(0, t) * 100)
    return f"{left}{c // 6000:02d}:{c % 6000 // 100:02d}.{c % 100:02d}{right}"


def split_lines(words):
    """Group (start, end, text) words into short display lines."""
    lines, line = [], []
    for w in words:
        if line:
            length = sum(len(x[2]) + 1 for x in line) + len(w[2])
            if length > MAX_CHARS or w[0] - line[-1][1] > MAX_PAUSE:
                lines.append(line)
                line = []
        line.append(w)
    if line:
        lines.append(line)
    return lines


def to_lrc(segments):
    lines = []
    for seg in segments:
        words = [(w.start, w.end, w.word.strip()) for w in (seg.words or []) if w.word.strip()]
        if not words and seg.text.strip():
            words = [(seg.start, seg.end, seg.text.strip())]
        lines += split_lines(words)
        if words:
            print(stamp(words[0][0]), " ".join(w[2] for w in words), flush=True)
    out = []
    for i, line in enumerate(lines):
        text = " ".join(stamp(w[0], "<", ">") + w[2] for w in line)
        out.append(stamp(line[0][0]) + text)
        end = line[-1][1]
        if i + 1 == len(lines) or lines[i + 1][0][0] - end > LONG_GAP:
            out.append(stamp(end))      # an empty line clears the lyrics
    return "\n".join(out) + "\n"


def main():
    p = argparse.ArgumentParser(description="Make a timed lyrics file from a song or video")
    p.add_argument("file", help="audio or video file")
    p.add_argument("--language", help="en, ta, hi, te, ml, kn ... (default: detect)")
    p.add_argument("--model", default="small", help="tiny, base, small, medium or large-v3")
    a = p.parse_args()
    if not os.path.isfile(a.file):
        sys.exit(f"File not found: {a.file}")

    from faster_whisper import WhisperModel
    print(f"Loading the '{a.model}' model (the first time downloads it) ...")
    model = WhisperModel(a.model, device="cpu", compute_type="int8")
    segments, info = model.transcribe(a.file, language=a.language, word_timestamps=True,
                                      condition_on_previous_text=False)
    print(f"Language: {info.language}. Listening, please wait ...")
    lrc = to_lrc(segments)
    if not lrc.strip():
        sys.exit("No words were found in this file.")
    out = os.path.splitext(a.file)[0] + ".lrc"
    if os.path.exists(out):
        out = os.path.splitext(a.file)[0] + "_new.lrc"
    with open(out, "w", encoding="utf-8") as f:
        f.write(lrc)
    print(f"\nSaved: {out}\nCheck the words before you use it.")


if __name__ == "__main__":
    main()

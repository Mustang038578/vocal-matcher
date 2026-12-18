#!/usr/bin/env bash
# Reproduces the Westwood analysis inputs:
#  1. looks up the official 30-second previews on the public iTunes Search API (no account needed),
#  2. downloads them, converts to 44.1 kHz WAV,
#  3. separates vocals with audio-separator (UVR-MDX-NET-Voc_FT, model downloaded from GitHub on first run),
#  4. builds the separation control (dry test vocals mixed into an instrumental, then separated again),
#  5. runs measure.js on everything.
# Needs: curl, ffmpeg, python3 (venv), node. Network: itunes.apple.com, audio-ssl.itunes.apple.com, github.com, pypi.org.
# Audio stays in $WW_DIR (default prototype/.westwood-work, git-ignored). Do not commit or redistribute the previews.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../.." && pwd)"
WW_DIR="${WW_DIR:-$root/.westwood-work}"
FIX="${VM_FIXTURES:-$root/tests/fixtures}"
mkdir -p "$WW_DIR"/{audio,sep,base,ctrl,models}
cd "$WW_DIR"

if [ ! -x venv/bin/audio-separator ]; then
  python3 -m venv venv
  venv/bin/pip -q install "audio-separator[cpu]" audioread standard-aifc standard-sunau
fi
SEP() { venv/bin/audio-separator "$1" -m UVR-MDX-NET-Voc_FT.onnx --model_file_dir models --output_dir "$2" --output_format WAV >/dev/null 2>&1; }

# --- Westwood reference songs (Apple Music artist id 1719387562) ---
curl -sf --retry 4 --retry-delay 3 --retry-all-errors "https://itunes.apple.com/lookup?id=1719387562&entity=song&limit=200&country=US" -o artist.json
python3 - <<'EOF' > picks.tsv
import json
d = json.load(open("artist.json"))
want = {"legroom": "Legroom", "ur-all-mine": "Ur All Mine", "separation": "Separation (feat. onlywoke)", "crying-alive": "Crying Alive",
        "right-now": "Right Now", "just-touched-down": "JUST TOUCHED DOWN", "the-man": "The Man", "something-2-prove": "Something 2 Prove"}
for k, n in want.items():
    r = [x for x in d["results"][1:] if x.get("trackName") == n and x.get("artistName") == "Westwood" and x.get("previewUrl")][0]
    print(k, r["trackId"], r["previewUrl"], r.get("collectionName"), sep="\t")
EOF
while IFS=$'\t' read -r k id url coll; do
  [ -f "sep/$k.vocal.wav" ] && continue
  curl -sf --retry 4 --retry-delay 3 --retry-all-errors -o "audio/$k.m4a" "$url"
  ffmpeg -nostdin -v error -y -i "audio/$k.m4a" -ar 44100 -ac 2 "audio/$k.wav"
  SEP "audio/$k.wav" sep
  mv "sep/${k}_(Vocals)_UVR-MDX-NET-Voc_FT.wav" "sep/$k.vocal.wav"; mv "sep/${k}_(Instrumental)_UVR-MDX-NET-Voc_FT.wav" "sep/$k.inst.wav"
  echo "separated $k ($coll)"
done < picks.tsv

# --- genre baseline (same pipeline) ---
python3 - <<'EOF' > base/picks.tsv
import json, urllib.request, urllib.parse
q = [("bl-toliver", "Don Toliver", "No Idea"), ("bl-laroi", "The Kid LAROI", "WITHOUT YOU"), ("bl-juice", "Juice WRLD", "Lucid Dreams"),
     ("bl-tecca", "Lil Tecca", "Ransom"), ("bl-lonely", "Destroy Lonely", "if looks could kill"), ("bl-uzi", "Lil Uzi Vert", "XO Tour Llif3"),
     ("bl-trippie", "Trippie Redd", "Miss The Rage")]
for k, a, t in q:
    u = "https://itunes.apple.com/search?" + urllib.parse.urlencode({"term": a + " " + t, "entity": "song", "limit": 10, "country": "US"})
    rs = [r for r in json.load(urllib.request.urlopen(u))["results"] if a.lower() in r["artistName"].lower() and t.lower() in r["trackName"].lower() and r.get("previewUrl")]
    print(k, rs[0]["trackName"], rs[0]["artistName"], rs[0]["previewUrl"], sep="\t")
EOF
while IFS=$'\t' read -r k t a url; do
  [ -f "base/$k.vocal.wav" ] && continue
  curl -sf --retry 4 --retry-delay 3 --retry-all-errors -o "base/$k.m4a" "$url"
  ffmpeg -nostdin -v error -y -i "base/$k.m4a" -ar 44100 -ac 2 "base/$k.wav"
  SEP "base/$k.wav" base
  mv "base/${k}_(Vocals)_UVR-MDX-NET-Voc_FT.wav" "base/$k.vocal.wav"; mv "base/${k}_(Instrumental)_UVR-MDX-NET-Voc_FT.wav" "base/$k.inst.wav"
  echo "separated baseline $k ($a - $t)"
done < base/picks.tsv

# --- separation control: dry, untuned test vocals mixed into an instrumental and separated again ---
for v in my_vocal reference; do
  [ -f "ctrl/$v.sep.wav" ] && continue
  ffmpeg -nostdin -v error -y -i "$FIX/$v.wav" -t 30 -ar 44100 -ac 2 "ctrl/$v.dry.wav"
  ffmpeg -nostdin -v error -y -i "ctrl/$v.dry.wav" -i sep/legroom.inst.wav -filter_complex "[0][1]amix=inputs=2:normalize=0,alimiter=limit=0.95" "ctrl/$v.mix.wav"
  SEP "ctrl/$v.mix.wav" ctrl
  mv "ctrl/${v}.mix_(Vocals)_UVR-MDX-NET-Voc_FT.wav" "ctrl/$v.sep.wav"
done

# --- measurements ---
args=""
for k in legroom ur-all-mine separation crying-alive right-now just-touched-down the-man something-2-prove; do args="$args $k=sep/$k.vocal.wav,sep/$k.inst.wav"; done
node "$here/measure.js" $args ctrl_myvocal_dry=ctrl/my_vocal.dry.wav ctrl_myvocal_sep=ctrl/my_vocal.sep.wav ctrl_ref_dry=ctrl/reference.dry.wav ctrl_ref_sep=ctrl/reference.sep.wav > metrics.json
args=""
for k in bl-toliver bl-laroi bl-juice bl-tecca bl-lonely bl-uzi bl-trippie; do args="$args $k=base/$k.vocal.wav,base/$k.inst.wav"; done
node "$here/measure.js" $args > base/metrics.json
echo "done: $WW_DIR/metrics.json and $WW_DIR/base/metrics.json. Next: node $here/derive.js && node $here/final-check.js"

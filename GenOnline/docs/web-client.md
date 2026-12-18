# Web client

The web client is Zero Hour built for WebAssembly. It runs in a desktop browser for testing and for watching replays on
any operating system with one build. It is not published for players. The page ships no game data: it reads the Zero
Hour and Generals folders of a copy the tester owns.

## Get a build

- Download the `GeneralsMD-web` artifact of a Generals Online CI run, or
- build it with emsdk 7.0.5:

```sh
source <emsdk>/emsdk_env.sh
cmake --preset web
cmake --build --preset web
```

The page is in `build/web/GeneralsMD`: `index.html`, `genonline_zerohour.js`, `genonline_zerohour.wasm`, the two worker
scripts and `serve.py`.

## Run it

```sh
python3 serve.py
```

Run it in the page folder, or pass the folder: `python3 GenOnline/web/serve.py build/web/GeneralsMD`. Then open
<http://localhost:8000/> in Chrome or Edge. Firefox and Safari are not tested.

The game needs shared memory for its threads and audio. A browser allows it only when the page is served with the
`Cross-Origin-Opener-Policy: same-origin` and `Cross-Origin-Embedder-Policy: require-corp` headers. `serve.py` sends
them and listens on `127.0.0.1` only. A plain file server or opening `index.html` from disk does not work.

## Use it

The Zero Hour folder needs the Generals Online data pack of the build, `data/genonline_zerohour@<version>.gpk`. Without
it the game shows the retail menus, and a release-tagged build exits.

1. Choose the Zero Hour folder and the Generals folder of the installed game, then press Import. The browser copies
   them into its own storage for this page, about 2.6 GB. Import again after the game files change.
   Play and the replay picker stay off until an import finishes.
2. Press Play to start the game.
3. To watch a replay, pick a `.rep` file with "Watch a Zero Hour replay". The page saves it in the replays folder of the
   game and starts it.
4. The game runs once per page. Reload the page to start it again.

A replay address in the page address starts that replay directly, for example
`http://localhost:8000/?replay=https://genonline-matchdata-live.s3.de.io.cloud.ovh.net/replays/<date>/<match>/<player>/<file>.rep`.
The page saves it in the replays folder like a picked file. `serve.py` fetches replays from the Generals Online match
data storage for the page, because that storage sends no cross-origin headers. A replay address on the page's own server
also works. Other sites are refused.

Command line arguments go in the address as `arg` entries, for example
`http://localhost:8000/?arg=-quickstart` or `?arg=-headless&arg=-replay&arg=match.rep`.

## Check replays without a browser

The `web-node` preset builds the same game for Node. It reads the game files from disk and checks replays headlessly:

```sh
cmake --preset web-node
cmake --build --preset web-node
cd <game folder>
GGC_NO_AUDIO=1 node <repo>/build/web-node/GeneralsMD/genonline_zerohour.js -headless -replay /path/to/match.rep
```

The game folder holds the retail archives and the `data` folder with the Generals Online data pack the replay was
recorded with. A replay name without a folder is read from the Replays folder in the user data folder of the game.

## Limits

- The intro and briefing videos do not play. The screen stays black for their length.
- Online play is off.
- The browser starts audio after the first click or key press on the page.

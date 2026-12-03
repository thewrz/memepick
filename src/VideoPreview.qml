import QtQuick
import QtMultimedia

// Kept in its own file and loaded by URL, so the multimedia backend is only pulled into the
// process the first time a video tile is actually played.
VideoOutput {
    id: output

    property url source

    fillMode: VideoOutput.PreserveAspectCrop

    MediaPlayer {
        source: output.source
        videoOutput: output
        loops: MediaPlayer.Infinite
        onSourceChanged: play()
    }
}

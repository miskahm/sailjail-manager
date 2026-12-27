.pragma library

function client(catalog, id) {
    var match, count = 0
    for (var i = 0; catalog && i < catalog.length; ++i) {
        var app = catalog[i]
        if (app.id === id) return app
        if (app.binary && app.binary === id && id !== "invoker" && id !== "sailfish-qml") {
            match = app
            ++count
        }
    }
    return count === 1 ? match : {id:id, name:id}
}

function title(row) {
    return row.kind === "Audio" ? "Playback stream" :
           row.kind === "Microphone" ? "Microphone stream" :
           row.kind === "Location" ? "Location request" :
           row.kind === "Camera" ? "Camera preview" :
           row.kind === "Internet" ? "TCP connection" : row.kind + " file"
}

function date(ms) { return Qt.formatDateTime(new Date(ms), "d MMM yyyy, hh:mm") }

function when(row, state, compact) {
    if (!row.end && state.running) return compact ? "Active" : "Active since " + date(row.start)
    var ms = row.end || row.start
    if (!compact) return date(ms)
    var minutes = Math.floor((state.now - ms) / 60000)
    if (minutes < 1) return "Just now"
    if (minutes < 60) return minutes + " min ago"
    if (minutes < 1440) return Math.floor(minutes / 60) + " h ago"
    return Qt.formatDate(new Date(ms), "d MMM")
}

function last(state, catalog, id, permission) {
    if (!state.enabled && !state.rows.length) return ""
    var extended = ["Camera", "Internet", "Pictures", "Documents", "Downloads", "Music", "Videos"]
    if (extended.indexOf(permission) < 0 && ["Audio","Location","Microphone"].indexOf(permission) < 0)
        return "Tracking unavailable"
    for (var i = 0; i < state.rows.length; ++i) {
        var row = state.rows[i]
        if (row.kind !== permission || client(catalog, row.app).id !== id) continue
        if (!row.end && state.running) return when(row, state, false)
        return title(row) + " · " + when(row, state, false)
    }
    if (!state.extended && extended.indexOf(permission) >= 0) return "Extended monitoring off"
    return "No observations in history"
}

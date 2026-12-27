.pragma library

// Review priorities, not a platform classification or evidence of actual use.
var risks = {
    Audio: "Playback and possible recording",
    Privileged: "Privileged user data",
    Accounts: "Access to accounts",
    ApplicationInstallation: "Installing software",
    Calendar: "Appointments and schedules",
    CallRecordings: "Recorded conversations",
    Camera: "Photo and video capture",
    CommunicationHistory: "Call and message history",
    Contacts: "Personal address book",
    Documents: "Personal documents",
    Email: "Email data",
    GnuPG: "Cryptographic identity data",
    Location: "Device position",
    Messages: "Private conversations",
    Microphone: "Audio capture",
    Phone: "Phone calls",
    Pictures: "Personal photos",
    RemovableMedia: "Files on removable storage",
    Secrets: "Stored secrets",
    UserDirs: "Multiple personal folders",
    Videos: "Personal videos"
}

function reason(name) {
    return Object.prototype.hasOwnProperty.call(risks, name) ? risks[name] : ""
}

function contains(text, query) {
    return text.toLowerCase().indexOf(query) !== -1
}

function compare(a, b) {
    return a.name.toLowerCase().localeCompare(b.name.toLowerCase())
}

function browse(apps, tab, filter, scope, sort, search) {
    var query = search.trim().toLowerCase()
    var grouped = tab !== 0 && !filter
    var rows = [], groups = Object.create(null)
    var sensitive = 0, affected = 0, disabled = 0, compatibility = 0, unknown = 0
    for (var i = 0; i < apps.length; ++i) {
        var app = apps[i]
        if (app.mode === "None") ++disabled
        else if (app.mode === "Compatibility") ++compatibility
        else if (!app.granted) ++unknown
        var requested = app.requested || [], granted = app.granted || []
        var selected = [], count = 0
        var all = requested.slice()
        for (var g = 0; g < granted.length; ++g) {
            if (reason(granted[g])) ++count
            if (all.indexOf(granted[g]) < 0) all.push(granted[g])
        }
        sensitive += count
        if (count) ++affected
        for (var j = 0; j < all.length; ++j) {
            var p = all[j], allowed = granted.indexOf(p) >= 0
            if (tab === 2 ? !allowed || !reason(p) :
                scope === 0 ? requested.indexOf(p) < 0 : scope === 1 ? !allowed : allowed) continue
            selected.push(p)
            if (!grouped || !contains(p + " " + reason(p), query)) continue
            if (!groups[p]) {
                groups[p] = {id:p, name:p, count:0, risk:reason(p), granted:0}
                rows.push(groups[p])
            }
            groups[p].count++
            if (allowed) groups[p].granted++
        }
        if (grouped || (filter && selected.indexOf(filter) < 0) ||
                (scope && !selected.length)) continue
        if (!contains(app.name + " " + app.id + " " + selected.join(" "), query)) continue
        rows.push({id:app.id, name:app.name || app.id, icon:app.icon || "",
                   count:selected.length, risk:count, mode:app.mode,
                   granted:granted.length, requested:requested.length,
                   allowed:granted.indexOf(filter) >= 0})
    }
    rows.sort(function(a,b) {
        if (sort === 1 && a.count !== b.count) return b.count - a.count
        if (sort === 2 && Number(!!a.risk) !== Number(!!b.risk)) return a.risk ? -1 : 1
        if (sort === 2 && !grouped && a.risk !== b.risk) return b.risk - a.risk
        return compare(a,b)
    })
    var excluded = []
    if (disabled) excluded.push(disabled + " unsandboxed")
    if (compatibility) excluded.push(compatibility + " compatibility")
    if (unknown) excluded.push(unknown + " unknown")
    return {rows:rows, sensitive:sensitive, affected:affected, excluded:excluded.join(" · ")}
}

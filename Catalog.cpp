#include "Catalog.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <set>
using namespace std;
namespace music {
template<class T>
const T* findItem(const vector<T>& items, int id) {
    // The same loop works for all four object types.
    for (const T& item : items) {
        if (item.id == id) return &item;
    }
    return nullptr; // no object with this id
}
template<class T>
bool removeItem(vector<T>& items, int id) {
    for (typename vector<T>::iterator it = items.begin(); it != items.end(); ++it) {
        if (it->id == id) {
            items.erase(it); // iterator is no longer valid after erase
            return true;
        }
    }
    return false;
}
bool validName(const string& name) {
    // Reject empty names and line breaks in the text file.
    return name.find_first_not_of(" \t") != string::npos && name.find_first_of("\r\n") == string::npos;
}
bool NameSort::less(const Track& a, const Track& b) const {
    return a.name < b.name;
}
bool DurationSort::less(const Track& a, const Track& b) const {
    return a.duration < b.duration;
}
const Artist* Catalog::findArtist(int id) const { return findItem(artists, id); }
const Album* Catalog::findAlbum(int id) const { return findItem(albums, id); }
const Track* Catalog::findTrack(int id) const { return findItem(tracks, id); }
const Playlist* Catalog::findPlaylist(int id) const { return findItem(playlists, id); }
int Catalog::addArtist(const string& name) {
    if (!validName(name) || nextId == numeric_limits<int>::max()) return 0;
    // Use the current id and increase it for the next object.
    artists.push_back({nextId, name});
    return nextId++;
}
int Catalog::addAlbum(int artistId, const string& name) {
    // An album must belong to an existing artist.
    if (!findArtist(artistId) || !validName(name) || nextId == numeric_limits<int>::max()) return 0;
    albums.push_back({nextId, artistId, name});
    return nextId++;
}
int Catalog::addTrack(int albumId, const string& name, int duration) {
    // Duration must be positive and the album must exist.
    if (!findAlbum(albumId) || !validName(name) || duration <= 0 || nextId == numeric_limits<int>::max()) return 0;
    tracks.push_back({nextId, albumId, name, duration});
    return nextId++;
}
int Catalog::addPlaylist(const string& name) {
    if (!validName(name) || nextId == numeric_limits<int>::max()) return 0;
    // A new playlist starts with an empty list of track ids.
    playlists.push_back({nextId, name, {}});
    return nextId++;
}
bool Catalog::removeArtist(int id) {
    for (const Album& album : albums) {
        if (album.artistId == id) return false; // remove albums first
    }
    return removeItem(artists, id);
}
bool Catalog::removeAlbum(int id) {
    // Do not leave tracks without an album.
    for (const Track& track : tracks) {
        if (track.albumId == id) return false;
    }
    return removeItem(albums, id);
}
bool Catalog::removeTrack(int id) {
    if (!removeItem(tracks, id)) return false;
    for (Playlist& playlist : playlists) { // remove old track links
        // remove moves matching ids to the end, erase cuts them off.
        playlist.tracks.erase(remove(playlist.tracks.begin(), playlist.tracks.end(), id), playlist.tracks.end());
    }
    return true;
}
bool Catalog::removePlaylist(int id) { return removeItem(playlists, id); }
bool Catalog::addToPlaylist(int playlistId, int trackId) {
    if (!findTrack(trackId)) return false;
    for (Playlist& playlist : playlists) {
        if (playlist.id != playlistId) continue;
        // Do not add the same track twice.
        if (find(playlist.tracks.begin(), playlist.tracks.end(), trackId) != playlist.tracks.end()) return false;
        playlist.tracks.push_back(trackId);
        return true;
    }
    return false;
}
bool Catalog::removeFromPlaylist(int playlistId, int trackId) {
    for (Playlist& playlist : playlists) {
        if (playlist.id != playlistId) continue;
        // Find the position of the track in this playlist.
        vector<int>::iterator it = find(playlist.tracks.begin(), playlist.tracks.end(), trackId);
        if (it == playlist.tracks.end()) return false;
        playlist.tracks.erase(it);
        return true;
    }
    return false;
}
long long Catalog::totalDuration(int playlistId) const {
    const Playlist* playlist = findPlaylist(playlistId);
    if (!playlist) return -1;
    long long total = 0; // sum can be larger than int
    for (int id : playlist->tracks) total += findTrack(id)->duration;
    return total;
}
static string lowerCase(string value) {
    // convert a copy so the original name stays unchanged
    for (char& ch : value) ch = static_cast<char>(tolower(static_cast<unsigned char>(ch)));
    return value;
}
vector<Track> Catalog::search(const string& query) const {
    string lowerQuery = lowerCase(query);
    vector<Track> result;
    for (const Track& track : tracks) {
        // Find the artist through the album id.
        const Artist* artist = findArtist(findAlbum(track.albumId)->artistId);
        // compare names without taking letter case into account
        if (lowerCase(track.name).find(lowerQuery) != string::npos ||
            lowerCase(artist->name).find(lowerQuery) != string::npos) result.push_back(track);
    }
    return result;
}
vector<Track> Catalog::sorted(const SortStrategy& strategy) const {
    vector<Track> result = tracks; // keep the original order in the catalog
    // Tracks with equal values keep their previous order.
    stable_sort(result.begin(), result.end(), [&strategy](const Track& a, const Track& b) {
        return strategy.less(a, b);
    });
    return result;
}
void Catalog::printTrack(const Track& track, ostream& out) const {
    const Album* album = findAlbum(track.albumId); // get album and artist names
    out << track.id << ": " << findArtist(album->artistId)->name << " - " << track.name
        << " (" << album->name << ", " << track.duration / 60 << ':'
        // Print seconds with two digits, for example 3:05.
        << setfill('0') << setw(2) << track.duration % 60 << setfill(' ') << ")\n";
}
bool Catalog::printArtists(ostream& out) const {
    out << "Artists:\n";
    for (const Artist& artist : artists) out << artist.id << ": " << artist.name << '\n';
    if (artists.empty()) out << "No artists\n";
    return !artists.empty();
}
bool Catalog::printAlbums(ostream& out) const {
    out << "Albums:\n";
    // show the artist too because album names can be the same
    for (const Album& album : albums) out << album.id << ": " << album.name << " (" << findArtist(album.artistId)->name << ")\n";
    if (albums.empty()) out << "No albums\n";
    return !albums.empty();
}
bool Catalog::printTracks(ostream& out) const {
    out << "Tracks:\n";
    for (const Track& track : tracks) printTrack(track, out);
    if (tracks.empty()) out << "No tracks\n";
    return !tracks.empty();
}
bool Catalog::printPlaylists(ostream& out) const {
    out << "Playlists:\n";
    for (const Playlist& playlist : playlists) {
        out << playlist.id << ": " << playlist.name << " (" << totalDuration(playlist.id) << " sec)\n";
    }
    if (playlists.empty()) out << "No playlists\n";
    return !playlists.empty();
}
bool Catalog::printPlaylistTracks(int playlistId, bool included, ostream& out) const {
    const Playlist* playlist = findPlaylist(playlistId);
    if (!playlist) return false;
    bool found = false;
    out << (included ? "Tracks in playlist:\n" : "Available tracks:\n");
    for (const Track& track : tracks) {
        // only show tracks that can be added or removed
        bool member = find(playlist->tracks.begin(), playlist->tracks.end(), track.id) != playlist->tracks.end();
        if (member == included) {
            printTrack(track, out);
            found = true;
        }
    }
    if (!found) out << "No tracks to select\n";
    return found;
}
void Catalog::print(ostream& out) const {
    printArtists(out);
    printAlbums(out);
    printTracks(out);
    printPlaylists(out);
    for (const Playlist& playlist : playlists) {
        out << playlist.name << ":\n";
        for (int id : playlist.tracks) printTrack(*findTrack(id), out);
    }
}
bool Catalog::save(const string& path) const {
    ofstream out(path);
    if (!out) return false;
    // Save the file version and the next free id.
    out << "MUSIC1 " << nextId << '\n';
    // quoted keeps names with spaces together.
    for (const Artist& a : artists) out << "A " << a.id << ' ' << quoted(a.name) << '\n';
    for (const Album& a : albums) out << "B " << a.id << ' ' << a.artistId << ' ' << quoted(a.name) << '\n';
    for (const Track& t : tracks) out << "T " << t.id << ' ' << t.albumId << ' ' << t.duration << ' ' << quoted(t.name) << '\n';
    // Save the number of tracks before writing their ids.
    for (const Playlist& p : playlists) {
        out << "P " << p.id << ' ' << quoted(p.name) << ' ' << p.tracks.size();
        for (int id : p.tracks) out << ' ' << id;
        out << '\n';
    }
    out << "END\n";
    out.close(); // check for errors when writing the file
    return !out.fail();
}
bool Catalog::load(const string& path) {
    ifstream in(path);
    Catalog temp; // keep current data if file is bad
    string header;
    if (!(in >> header >> temp.nextId) || header != "MUSIC1" || temp.nextId < 1) return false;
    set<int> ids; // detect repeated ids in the file
    string type;
    while (in >> type) {
        if (type == "END") {
            in >> ws;
            if (!in.eof()) return false;
            *this = temp; // replace data only after reading the whole file
            return true;
        }
        // Every saved id must be unique and below nextId.
        int id;
        if (!(in >> id) || id <= 0 || id >= temp.nextId || !ids.insert(id).second) return false;
        if (type == "A") {
            Artist a{id, ""};
            if (!(in >> quoted(a.name)) || !validName(a.name)) return false;
            temp.artists.push_back(a);
        } else if (type == "B") { // artists are already loaded
            Album a{id, 0, ""};
            if (!(in >> a.artistId >> quoted(a.name)) || !temp.findArtist(a.artistId) || !validName(a.name)) return false;
            temp.albums.push_back(a);
        } else if (type == "T") { // albums are already loaded
            Track t{id, 0, "", 0};
            if (!(in >> t.albumId >> t.duration >> quoted(t.name)) || !temp.findAlbum(t.albumId) || t.duration <= 0 || !validName(t.name)) return false;
            temp.tracks.push_back(t);
        } else if (type == "P") {
            Playlist p{id, "", {}};
            size_t count; // number of track ids to read
            if (!(in >> quoted(p.name) >> count) || !validName(p.name) || count > temp.tracks.size()) return false;
            temp.playlists.push_back(p);
            for (size_t i = 0; i < count; ++i) {
                int trackId;
                if (!(in >> trackId) || !temp.addToPlaylist(id, trackId)) return false;
            }
        } else return false;
    }
    return false; // file ended without END
}
}

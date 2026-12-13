#pragma once
#include <string>
#include <vector>
#include <iosfwd>

namespace music {
// Each object has its own id.
struct Artist {
    int id;
    std::string name;
};
struct Album {
    int id;
    int artistId; // link to an artist
    std::string name;
};
struct Track {
    int id;
    int albumId; // link to an album
    std::string name;
    int duration; // seconds
};
struct Playlist {
    int id;
    std::string name;
    std::vector<int> tracks; // store ids, not copies of tracks
};
class SortStrategy {
public:
    virtual ~SortStrategy() = default;
    // Each sorting method decides which track goes first.
    virtual bool less(const Track& a, const Track& b) const = 0;
};
class NameSort : public SortStrategy {
public:
    bool less(const Track& a, const Track& b) const override;
};
class DurationSort : public SortStrategy {
public:
    bool less(const Track& a, const Track& b) const override;
};
class Catalog {
private:
    std::vector<Artist> artists;
    std::vector<Album> albums;
    std::vector<Track> tracks;
    std::vector<Playlist> playlists;
    int nextId = 1; // shared counter for all objects
public:
    int addArtist(const std::string& name);
    int addAlbum(int artistId, const std::string& name);
    int addTrack(int albumId, const std::string& name, int duration);
    int addPlaylist(const std::string& name);
    bool removeArtist(int id);
    bool removeAlbum(int id);
    bool removeTrack(int id);
    bool removePlaylist(int id);
    bool addToPlaylist(int playlistId, int trackId);
    bool removeFromPlaylist(int playlistId, int trackId);
    long long totalDuration(int playlistId) const;
    const Artist* findArtist(int id) const;
    const Album* findAlbum(int id) const;
    const Track* findTrack(int id) const;
    const Playlist* findPlaylist(int id) const;
    std::vector<Track> search(const std::string& query) const;
    std::vector<Track> sorted(const SortStrategy& strategy) const;
    bool printArtists(std::ostream& out) const;
    bool printAlbums(std::ostream& out) const;
    bool printTracks(std::ostream& out) const;
    bool printPlaylists(std::ostream& out) const;
    bool printPlaylistTracks(int playlistId, bool included, std::ostream& out) const;
    void print(std::ostream& out) const;
    void printTrack(const Track& track, std::ostream& out) const;
    bool save(const std::string& path) const;
    bool load(const std::string& path);
};
}

#include "Catalog.h"
#include <iostream>
#include <sstream>
#include <fstream>
#include <filesystem>
#include <stdexcept>
using namespace std;
using namespace music;
void check(bool result) {
    if (!result) throw runtime_error("Test failed");
}
int main() {
    // Create a small catalog for the tests.
    Catalog c;
    int a = c.addArtist("Linkin Park");
    int b = c.addAlbum(a, "Meteora");
    int t = c.addTrack(b, "Numb", 185);
    int u = c.addTrack(b, "Breaking the Habit", 196);
    int p = c.addPlaylist("Favorites");
    check(a && b && t && u && p);
    // Check invalid names, ids and duration.
    check(!c.addArtist(" "));
    check(!c.addAlbum(-1, "Album"));
    check(!c.addTrack(b, "Bad", 0));
    check(!c.addTrack(-1, "Bad", 1));
    check(!c.addPlaylist(""));
    // Objects with dependent albums or tracks cannot be removed.
    check(!c.removeArtist(a));
    check(!c.removeAlbum(b));
    // Check playlist links and repeated tracks.
    check(c.addToPlaylist(p, t));
    check(!c.addToPlaylist(p, t));
    check(!c.addToPlaylist(p, -1));
    check(!c.addToPlaylist(-1, t));
    // check that the selection lists show the correct objects
    ostringstream available, included, artistsList;
    check(c.printArtists(artistsList));
    check(artistsList.str().find("Linkin Park") != string::npos);
    check(c.printPlaylistTracks(p, false, available));
    check(available.str().find("Breaking the Habit") != string::npos);
    check(available.str().find("Numb") == string::npos);
    check(c.printPlaylistTracks(p, true, included));
    check(included.str().find("Numb") != string::npos);
    check(included.str().find("Breaking the Habit") == string::npos);
    check(c.addToPlaylist(p, u));
    check(c.totalDuration(p) == 381); // 185 + 196 seconds
    check(c.totalDuration(-1) == -1);
    // Search by artist and track name.
    check(c.search("Linkin").size() == 2);
    check(c.search("Numb").size() == 1);
    check(c.search("nUmB").size() == 1);
    check(c.search("LINKIN").size() == 2);
    check(c.search("missing").empty());
    // The two sorting methods give different first tracks.
    NameSort ns;
    DurationSort ds;
    check(c.sorted(ns).front().id == u);
    check(c.sorted(ds).front().id == t);
    // Use a separate file so tests do not touch the real catalog.
    const string path = "test_catalog.tmp";
    check(c.save(path));
    Catalog loaded; // simulate a new program run
    check(loaded.load(path));
    check(loaded.totalDuration(p) == 381);
    check(loaded.findTrack(t)->name == "Numb");
    // New ids must not overlap with saved ids.
    check(loaded.addArtist("New") > p);
    check(loaded.removeFromPlaylist(p, u));
    check(!loaded.removeFromPlaylist(p, u));
    check(loaded.removeTrack(t)); // also removes the link from the playlist
    check(loaded.totalDuration(p) == 0);
    check(loaded.removeTrack(u));
    check(loaded.removeAlbum(b));
    check(loaded.removeArtist(a));
    check(loaded.removePlaylist(p));
    // Write a broken file with a missing album.
    { ofstream out(path); out << "MUSIC1 5\nT 1 9 10 \"bad\"\nEND\n"; }
    check(!c.load(path)); // old data must stay unchanged
    check(c.totalDuration(p) == 381);
    filesystem::remove(path);
    cout << "All tests passed\n";
}

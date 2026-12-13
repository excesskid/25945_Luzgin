#include "Catalog.h"
#include <iostream>
#include <sstream>
#include <filesystem>
using namespace std;
using namespace music;
string readText(const string& prompt) {
    cout << prompt;
    string value;
    getline(cin, value); // read the whole name with spaces
    return value;
}
int readInt(const string& prompt) {
    while (cin) {
        // Read a line so bad input does not break cin.
        istringstream input(readText(prompt));
        int value;
        char extra; // reject input like 12abc
        if (input >> value && !(input >> extra)) return value;
        if (cin) cerr << "Enter a number\n";
    }
    return 0;
}
void menu() {
    cout << "\n1. Show catalog\n2. Add artist\n3. Add album\n4. Add track\n"
         << "5. Add playlist\n6. Add track to playlist\n7. Remove track from playlist\n"
         << "8. Remove artist\n9. Remove album\n10. Remove track\n11. Remove playlist\n"
         << "12. Search\n13. Sort by name\n14. Sort by duration\n0. Save and exit\n";
}
int main() {
    Catalog catalog;
    const string path = "catalog.txt";
    // Start with an empty catalog if there is no saved file.
    if (filesystem::exists(path) && !catalog.load(path)) {
        cerr << "Cannot load catalog\n";
        return 1;
    }
    while (cin) {
        menu();
        int choice = readInt("Choice: ");
        if (!cin) break;
        bool changed = false; // true only if an edit worked
        // Only options 2 to 11 change the catalog.
        bool edit = choice >= 2 && choice <= 11;
        int id;
        string name;
        switch (choice) {
        case 0:
            if (!catalog.save(path)) { cerr << "Cannot save catalog\n"; return 1; }
            return 0;
        case 1: catalog.print(cout); break;
        case 2: changed = catalog.addArtist(readText("Artist: ")) != 0; break;
        case 3: // connect the album to an artist
            if (!catalog.printArtists(cout)) { edit = false; break; }
            id = readInt("Artist id (0 to cancel): ");
            if (!id) { edit = false; break; }
            if (!catalog.findArtist(id)) break;
            changed = catalog.addAlbum(id, readText("Album: ")) != 0;
            break;
        case 4: // connect the track to an album
            if (!catalog.printAlbums(cout)) { edit = false; break; }
            id = readInt("Album id (0 to cancel): ");
            if (!id) { edit = false; break; }
            if (!catalog.findAlbum(id)) break;
            name = readText("Track: ");
            changed = catalog.addTrack(id, name, readInt("Duration in seconds: ")) != 0;
            break;
        case 5: changed = catalog.addPlaylist(readText("Playlist: ")) != 0; break;
        case 6:
        case 7: {
            if (!catalog.printPlaylists(cout)) { edit = false; break; }
            id = readInt("Playlist id (0 to cancel): ");
            if (!id) { edit = false; break; }
            if (!catalog.findPlaylist(id)) break;
            // when removing, show only tracks already in this playlist
            if (!catalog.printPlaylistTracks(id, choice == 7, cout)) { edit = false; break; }
            int trackId = readInt("Track id (0 to cancel): ");
            if (!trackId) { edit = false; break; }
            changed = choice == 6 ? catalog.addToPlaylist(id, trackId) : catalog.removeFromPlaylist(id, trackId);
            break;
        }
        case 8:
            if (!catalog.printArtists(cout)) { edit = false; break; }
            id = readInt("Artist id (0 to cancel): ");
            if (!id) { edit = false; break; }
            changed = catalog.removeArtist(id);
            break;
        case 9:
            if (!catalog.printAlbums(cout)) { edit = false; break; }
            id = readInt("Album id (0 to cancel): ");
            if (!id) { edit = false; break; }
            changed = catalog.removeAlbum(id);
            break;
        case 10:
            if (!catalog.printTracks(cout)) { edit = false; break; }
            id = readInt("Track id (0 to cancel): ");
            if (!id) { edit = false; break; }
            changed = catalog.removeTrack(id);
            break;
        case 11:
            if (!catalog.printPlaylists(cout)) { edit = false; break; }
            id = readInt("Playlist id (0 to cancel): ");
            if (!id) { edit = false; break; }
            changed = catalog.removePlaylist(id);
            break;
        case 12: {
            vector<Track> found = catalog.search(readText("Search: "));
            // tell the user when there are no matches
            if (found.empty()) cout << "No tracks found\n";
            for (const Track& track : found) catalog.printTrack(track, cout);
            break;
        }
        case 13: { // choose the name sorting strategy
            NameSort strategy;
            for (const Track& track : catalog.sorted(strategy)) catalog.printTrack(track, cout);
            break;
        }
        case 14: { // choose the duration sorting strategy
            DurationSort strategy;
            for (const Track& track : catalog.sorted(strategy)) catalog.printTrack(track, cout);
            break;
        }
        default: cerr << "Unknown option\n";
        }
        // Save after each successful edit, not after search or sorting.
        if (edit) {
            if (!changed) cerr << "Cannot change catalog: check ids and values\n";
            else if (!catalog.save(path)) { cerr << "Cannot save catalog\n"; return 1; }
            else cout << "Saved\n";
        }
    }
    return 0;
}

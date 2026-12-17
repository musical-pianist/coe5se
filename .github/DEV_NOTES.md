# Dev notes

What `dev` has gained since the last release, one line per change. CONTRIBUTING.md, "Dev notes", shows how to add yours.

---

Lua
- coe5.shopOffers(player, true) also lists magic items for sale, and coe5.recruitSquares finds squares where they can be bought
- coe5.aiBuyOffer now buys magic items for sale, with an optional receiver unit (AI players, and a human player's Recruit screen on Windows)
- The Lua reference, cheat sheet and hovers now use words instead of single letters for argument names, and scripts need no changes

Bugs
- On Mac, coe5.gen.specBlob's hotOnly argument now leaves squares below temperature 50 unchanged

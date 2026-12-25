# CrystalOTC 15.40

This branch targets a compatible Open Tibia server. The default login address remains the CrystalOTC localhost endpoint. Supply matching 15.40 assets in `data/things/1540/` with the catalog at the top level, alongside the appearances, static data and sprite files. The repository and CI artifact omit these files.

## Interoperability

The packet layouts were compared with [Kinetix OTClient at b8bea14](https://github.com/lucasgiovannibr/kinetix-otc/tree/b8bea140bb2214f758bb83261641b181783add67/src/client) and the [Tibia manual](https://www.tibia.com/gameguides/?section=characters&subtopic=manual). The UI uses CrystalOTC widgets and its existing images. No official binary or graphics are included in this change.

The wheel transmits 36 investments and an eight-bit mask in vessel order, most significant bit first. Only occupied slots send a 16-bit gem identifier. Zero is a valid identifier. The atelier and reward wall use dedicated 15.40 layouts. Planner codes contain the 36 investments and eight modifier triples as a 60-byte raw DEFLATE payload. Local presets are kept in wheelOfDestiny1540.json.

## Verification

Run the Lua scripts in `tests/lua` individually from the repository root with LuaJIT. They cover the vessel order, unlocks, preset layout, gem page transitions and reward claims using test doubles.

Before deployment, test with a 15.40 server and assets. Check login, map changes, all five vocations, wheel apply and reopen, gem reshaping, reward history, Elite and Platinum tasks and shop balances. Check that the log has no unknown opcodes or unread bytes. The exact visual match, the complete set of server messages and store transactions still need live validation. The normal store purchase path uses its original currency. Cosmetic Token spending is not enabled. Depot, podium and memorial decoding provides events for UI consumers.

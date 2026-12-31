# 5. The auction house

The random bots fill the auction house, and buy from you. It works out of the box: you do not have to change anything.

**Do these pages in this order:**

| Step | Page |
|---|---|
| 1. Server and maps | [install-guide-core-map-generation](install-guide-core-map-generation.md) |
| 2. Database | [installation-database-and-config](installation-database-and-config.md) |
| 3. Playerbots and settings | [install-mod-playerbots-and-config-settings](install-mod-playerbots-and-config-settings.md) |
| 4. Speed | [install-mod-playerbots-performance-and-config](install-mod-playerbots-performance-and-config.md) |
| **5. Auction house** | You are here |

> **Do not use a second auction house bot**, such as `mod-ah-bot`. You would get everything twice.

## How it works

| | |
|---|---|
| **Sellers** | Every auction has the name of a random bot. You see hundreds of different sellers |
| **Items** | New ones. No bot loses anything |
| **Which items** | Only what somebody can really get: loot, professions, quests. Not what a vendor always has |
| **When** | An empty auction house is full in a few minutes. After that it fills up every 15 minutes |
| **Prices** | By level, quality and how rarely an item drops. The demand changes every 5 days. Never below what a vendor pays |
| **Bots buy from you** | When your price is fair, after 10 minutes to 2 hours. Too expensive? A bot may write you a letter with the price it would pay |

## Where the settings are

In `playerbots.conf`, in the part **AUCTION HOUSE**. An older server has its own file, `playerbots-ah.conf`. That file is not used any more. Did you change something in it? Copy those lines to `playerbots.conf`.

## The settings that most people want

| I want | Setting | Default |
|---|---|---|
| No auction house bot | `Playerbots.AH.Enabled = 0` | 1 |
| Fewer or more auctions | `Playerbots.AH.AmountMultiplier`: 0.5 = half, 2 = twice as many | 1.0 |
| Cheaper or more expensive | `Playerbots.AH.PriceMultiplier`: 0.7 = twice as expensive | 0.35 |
| Bots buy more from players | `Playerbots.AH.AlwaysAvailableMoney`, in copper. 2000000 = 200 gold for each check | 2000000 |
| Bots buy nothing | `Playerbots.AH.AlwaysAvailableMoney = 0` | |
| Bots buy faster | `Playerbots.AH.ItemBuyMinInterval` and `...MaxInterval`, in seconds | 600, 7200 |
| No letters | `Playerbots.AH.SendMail = 0` | 1 |
| More bargains | `Playerbots.AH.UnderPriceProbability`: 0.05 = 5% of the auctions | 0.05 |
| Never sell these items | `Playerbots.AH.IgnoreItemIds`, with the numbers of the items | |
| One auction house for both sides | `AllowTwoSide.Interaction.Auction = 1` in `worldserver.conf` | 1 with `make config`, else 0 |
| No items above level 60 | `Playerbots.AH.MaxRequiredLevel = 60` | 80 |

## For one kind of item

Chapter 27 has a line for each kind of item and each quality. Two examples:

```ini
# 500 green weapons and pieces of armor, not 1500
Playerbots.AH.MaxAuctionCount.equip.green = 500

# ore of miners twice as expensive
Playerbots.AH.PriceMultiplier.Sell.trade.mining = 2.0
```

| Part of the name | It means |
|---|---|
| `MaxAuctionCount` | How many auctions at the same time |
| `MaxItemTypeCount` | How many of them with the same item |
| `PriceMultiplier.Sell` | The prices of the bots |
| `PriceMultiplier.Buy` | What bots pay to you |
| `equip`, `recipe`, `trade.mining` ... | The kind of item |
| `white`, `green`, `blue`, `epic` | The quality. Without it the line counts for all four |

## Commands

For game masters, in the game or in the console (there without the dot):

| Command | What it does |
|---|---|
| `.playerbots ah stats` | How many auctions there are, of bots and of players |
| `.playerbots ah price <item>` | What bots ask and pay for an item |
| `.playerbots ah update` | Checks now, and does not wait 15 minutes |
| `.playerbots ah clear` | The soft reset: ends the auctions of the bots within a minute. Those with a bid stay, and those of players too. The hard reset is `make delete-auctions SURE=yes` with the server stopped: also those with a bid, and a player gets the gold back |

**After a change:** type `.playerbots rndbot reload`, then `.playerbots ah clear`. The auction house fills again with the new settings. Settings with "Restart the server" in their text need a restart.

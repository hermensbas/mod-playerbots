# The settings of the core for speed

`worldserver.conf` has hundreds of settings. This page is about the few that have to do with speed: what they do, and when it helps to change them.

**Begin with [Speed](install-mod-playerbots-performance-and-config.md).** The number of bots, how many of them think, and MySQL usually matter more than the settings on this page.

> **We assume that you have a processor with 8 cores and 16 threads, and 32 GB of memory.** Our [conf/worldserver.conf](../conf/worldserver.conf) is based on that, and `make config` puts its values in your own file. Do you have another computer? Look at `MapUpdate.Threads` first.

After a change, start the server again. Some settings work at once with `.reload config`, but the threads do not.

## How the threads work

A thread is a worker. `MapUpdate.Threads` is how many workers the server has for the world.

In each update, every map is **one job**. A continent is one job. Each open dungeon, raid and battleground is a job of its own: five groups in the Deadmines are five jobs. A worker that is free takes the next job.

```text
MapUpdate.Threads = 4                time ->

worker 1   [ Eastern Kingdoms                      ]
worker 2   [ Kalimdor                    ]  waits
worker 3   [ Northrend      ][ Arathi Basin ]  waits
worker 4   [ Outland ][ Deadmines ][ Deadmines ]  waits
                                                   ^ the update is ready
```

- **No worker belongs to a continent.** In the next update another one can have it.
- **Two workers never share one map.** So an update always takes at least as long as the busiest continent.
- **The server waits for the last job.** Workers that are ready sleep, and that costs nothing.

### Which number?

**Count cores, not threads.** A processor with "8 cores, 16 threads" has 8 cores. Two threads share one core, so the number of cores is the safe one to start with.

- **Linux:** `lscpu -p=Core,Socket | grep -v '#' | sort -u | wc -l`. In a virtual machine, threads can look like cores.
- **Windows:** Task Manager, Performance, CPU: the number next to **Cores**, not the one next to **Logical processors**.

| Cores | `MapUpdate.Threads` | Why |
|---|---|---|
| 4 | 3 | One core stays free for MySQL and the rest |
| 6 | 5 | One for each of the four continents, and one for dungeons and battlegrounds |
| **8** | **8** | The same, with more room for dungeons and battlegrounds. This is our default |
| More than 8 | 8, or more | More can help when many dungeons and battlegrounds are open at the same time |

These are numbers to start with. The core itself has 1: then the maps are done one after the other.

### Do more threads help me?

Look at the processor while the server is slow. On Linux:

```bash
top -p $(pgrep -x worldserver)
```

Under `%CPU`, 100 is one worker that never waits. With 8 workers, 800 is the most.

| You see | It means | What helps |
|---|---|---|
| Mean is high, `%CPU` is far below the most | The workers probably wait for one busy continent | Fewer active bots, or a faster processor. More threads will not do much |
| Mean is high, `%CPU` is near the most | All workers are busy | More threads can help, when you have more cores |
| Mean is below 100 ms | The server is fast enough | Nothing |

## Memory

| Setting | Ours | Core | When to change it |
|---|---|---|---|
| `PreloadAllNonInstancedMapGrids` | 1 | 0 | 1 loads the whole world at the start, because bots walk everywhere. The core says that this takes about 9 GB more. With 0, each part loads when somebody gets there. Choose 0 when you have too little memory |
| `DontCacheRandomMovementPaths` | 0 | 0 | 1 uses less memory and more processor. Leave it |
| `Instance.UnloadDelay` | 1800000 | 1800000 | An empty dungeon stays in memory for 30 minutes. Many dungeons and little memory? Try `600000`, 10 minutes |

## Network

Bots have no connection. Only real players count here.

| Setting | Ours | Core | When to change it |
|---|---|---|---|
| `Network.Threads` | 2 | 1 | 1 for each 1000 real players |
| `Network.OutUBuff` | 8192 | 4096 | Memory for each player, in bytes. Leave it |
| `Compression` | 1 | 1 | 1 is fast, 9 is small. Higher only when your internet is slow, and it costs processor time |
| `ThreadPool` | 4 | 2 | Small work, such as the remote console. More is rarely needed |

## Database

| Setting | Ours | Core | When to change it |
|---|---|---|---|
| `...Database.WorkerThreads` | 1 | 1 | Saves in the background. **Leave it at 1:** with more, a newer save can overtake an older one |
| `...Database.SynchThreads` | 1 | 1 | Questions that the server waits for. 1 is enough for most servers |
| `PlayerSaveInterval` | 900000 | 900000 | Each character is saved every 15 minutes, bots too. `300000`, 5 minutes, is fine too: you lose less after a crash, and MySQL writes more |

MySQL has its own settings, and those often help more: [make MySQL fast enough for bots](installation-database-and-config.md#step-3-make-mysql-fast-enough-for-bots).

## How far you can see

`Visibility.Distance.Continents = 100`, `.Instances = 170` and `.BGArenas = 250`, in yards, as on the real servers.

The server checks all the time who sees whom, and twice as far is four times as much ground. So higher costs more. Lower is less work, but then your players see each other later. We leave them as they are.

## Log

| Setting | Ours | When to change it |
|---|---|---|
| `Logger.playerbots` | 5 | 4 writes less. 6 writes every decision of the bots in your group: only to find a mistake, it is slow |
| `Log.Async.Enable` | 0 | 1 lets another thread write the log. Try it only with a slow disk and much log |
| `RecordUpdateTimeDiffInterval` | 300000 | Every 5 minutes, Mean is in the log when an update takes longer than 100 ms. Leave it |

## Leave these as they are

| Setting | Why |
|---|---|
| `MapUpdateInterval = 10`, `MinWorldUpdateTime = 1` | The shortest time between two updates. On a busy server an update takes longer than that, so they change little |
| `UseProcessors = 0` | The system divides the cores better than you can |
| `ProcessPriority = 1` | Only for Windows: the server goes before other programs |
| `MoveMaps.Enable = 1` | The server uses the walking maps. This is already on. With 0, bots stand still and creatures walk through walls |
| `vmap.enableLOS`, `vmap.enableHeight`, `CheckGameObjectLoS = 1` | Without them, everybody shoots through walls and doors, and some bosses do not work |

## Did it help?

1. Write down **Mean** of `.server info`, at least 15 minutes after the start.
2. Change **one** setting, and start the server again.
3. Look again after 15 minutes, with about the same number of players and bots.

Mean goes up and down by itself. So a small difference says nothing.

**Back to:** [4. A fast server with bots](install-mod-playerbots-performance-and-config.md)

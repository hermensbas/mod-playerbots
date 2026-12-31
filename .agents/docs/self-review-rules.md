# Self-review rules

Project-specific rules for
[/self-review](https://github.com/eai-org/agent-toolkit/blob/main/skills/self-review/SKILL.md),
run on a PR before it is submitted or updated. Generic improvements to the review process itself belong to the skill, not here.
The [code-review.md](code-review.md) rules apply on top, as do the core's
`../../.agents/docs/self-review-rules.md` rules on pinning the review to a commit.

## Regression risk

Automated test coverage has not been implemented, and every bot runs an instance of the ai
so one change reaches impacts every bot on the server.

- `src/bot/class/<class>/`, `src/bot/instance/`: impact is mostly contained to the class or
  encounter touched.
- `src/bot/base/`, `src/bot/behaviour/`, `src/heartbeat/`, and shared values: one change alters every class and every
  strategy. Examine how the changed code is used elsewhere, not just the change itself.
- SQL: watch for a `DELETE` or `UPDATE` whose `WHERE` catches rows it should not, and for a
  translation update that misses one of the nine locales.

## What the reviewer verifies itself

Every assumption, wherever it comes from ([workflow.md](workflow.md#verify-every-assumption)), and:

- Every new action, trigger, strategy, and value name resolves to a registered creator, and no
  registration is left orphaned (grep per `ai-engine.md`).
- New per-tick work is behind a cheap check (`isUseful()`, a timer) or a cached value; a trigger
  that scans is a finding.
- No synchronous database query on a map-thread path.
- New `GetBotTextOrDefault` keys ship with their translation SQL.
- New config options are in `conf/playerbots.conf.dist` with a default and a comment.
- No action or trigger asks whether a player is near: only `BotActiveAlone` decides ([design.md](design.md)).
- The PR body's Impact Assessment matches the diff: per-tick work added is not ticked "None",
  and a changed default strategy set or config default is not ticked "No".
- Ported code carries its upstream notice and the PR's Code Provenance names the source; a
  missing credit is a finding.

## In-game testing

The author tests their change as reviewers cannot. Review for potential impact areas that
the author has not considered. Changes that can lead to increased per-tick work need to be
measured with `playerbots pmon stack` before and after.

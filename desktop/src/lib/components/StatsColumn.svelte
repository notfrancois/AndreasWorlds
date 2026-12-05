<script lang="ts">
  import { launcher } from "../launcher.svelte";
  import { timeAgo } from "../format";

  const server = $derived(launcher.selected);
  const status = $derived(launcher.selectedStatus);
  const online = $derived(status?.online ? status : null);
  const waiting = $derived(server !== null && !status);
</script>

<div class="stats">
  <article class="stat panel deep">
    <span class="label">Players</span>
    {#if waiting}
      <span class="skeleton bar"></span>
    {:else if online}
      <strong class="value cond">{online.players}<small>/{online.maxPlayers}</small></strong>
      <span class="slots" aria-hidden="true">
        {#each Array.from({ length: online.maxPlayers }, (_, i) => i) as slot (slot)}
          <i class:on={slot < online.players}></i>
        {/each}
      </span>
    {:else}
      <strong class="value cond">-</strong>
    {/if}
  </article>

  <article class="stat panel mid">
    <span class="label">Host</span>
    {#if waiting}
      <span class="skeleton bar"></span>
    {:else if online}
      <strong class="value text">{online.hostName || "Open seat"}</strong>
      <span class="note">{online.hostName ? "Runs the missions" : "First to join hosts"}</span>
    {:else}
      <strong class="value cond">-</strong>
    {/if}
  </article>

  <article class="stat panel deep">
    <span class="label">Story</span>
    {#if waiting}
      <span class="skeleton bar"></span>
    {:else if online?.world === "ready"}
      <strong class="value cond">Rev {online.revision}</strong>
      <span class="note">{online.autosave ? "Autosave on" : "Save points only"}</span>
    {:else if online?.world === "empty"}
      <strong class="value text">New world</strong>
      <span class="note">First host save starts it</span>
    {:else if online}
      <strong class="value text">No world</strong>
      <span class="note">This server keeps no save</span>
    {:else}
      <strong class="value cond">-</strong>
    {/if}
  </article>

  <article class="stat panel mid">
    <span class="label">Last save</span>
    {#if waiting}
      <span class="skeleton bar"></span>
    {:else if online}
      <strong class="value text">{online.savedAt ? timeAgo(online.savedAt) : "Never"}</strong>
      <span class="note">{online.savedBy ? `by ${online.savedBy}` : "Nothing saved yet"}</span>
    {:else}
      <strong class="value cond">-</strong>
    {/if}
  </article>
</div>

<style>
  .stats {
    grid-area: stats;
    display: grid;
    grid-template-rows: repeat(4, minmax(0, 1fr));
    gap: var(--gutter);
  }

  .stat {
    display: flex;
    flex-direction: column;
    justify-content: space-between;
    padding: 12px 14px 13px;
  }

  .value {
    font-size: 36px;
    font-weight: 700;
    line-height: 1;
  }

  .value small {
    font-size: 20px;
    opacity: 0.6;
  }

  .value.text {
    font-family: var(--font-ui);
    font-size: 17px;
    font-weight: 600;
    line-height: 1.15;
    overflow: hidden;
    text-overflow: ellipsis;
    white-space: nowrap;
  }

  .note {
    font-size: 12.5px;
    opacity: 0.75;
  }

  .slots {
    display: flex;
    gap: 3px;
  }

  .slots i {
    flex: 1;
    height: 6px;
    background: currentColor;
    opacity: 0.22;
  }

  .slots i.on {
    background: var(--accent);
    opacity: 1;
  }

  .bar {
    width: 70%;
    height: 22px;
  }
</style>

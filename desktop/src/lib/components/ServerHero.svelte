<script lang="ts">
  import { launcher } from "../launcher.svelte";
  import { pingTone, timeAgo } from "../format";
  import type { ServerEntry, ServerStatus } from "../types";
  import Icon from "./Icon.svelte";

  let { server, status }: { server: ServerEntry; status: ServerStatus | undefined } = $props();

  const probing = $derived(launcher.probing[server.id] === true);
  const online = $derived(status?.online ? status : null);
  const title = $derived(online?.worldName || server.name);
  const titleSize = $derived(title.length > 22 ? "s" : title.length > 14 ? "m" : "l");
</script>

<div class="hero">
  <div class="status">
    {#if !status}
      <span class="chip"><span class="dot pulse"></span>Checking</span>
    {:else if online && online.compatible}
      <span class="chip good"><span class="dot"></span>Online</span>
      <span class="facts mono">
        <span class={pingTone(online.ping)}>{online.ping} ms</span>
        <span class="sep">/</span>
        <span>v{online.version}</span>
      </span>
    {:else if online}
      <span class="chip warn"><Icon name="alert" size={12} />Version mismatch</span>
      <span class="facts mono">server v{online.version} / you v{launcher.info.version}</span>
    {:else}
      <span class="chip bad"><span class="dot"></span>Offline</span>
    {/if}
    <span class="spacer"></span>
    <button
      class="btn ghost icon"
      class:spin={probing}
      title="Refresh"
      aria-label="Refresh server"
      onclick={() => launcher.refresh(server.id)}
    >
      <Icon name="refresh" size={16} />
    </button>
    <button
      class="btn ghost icon"
      class:fav={server.favorite}
      title={server.favorite ? "Unpin" : "Pin to top"}
      aria-label="Toggle favorite"
      onclick={() => launcher.toggleFavorite(server.id)}
    >
      <Icon name="star" size={16} filled={server.favorite} />
    </button>
    <button
      class="btn ghost icon"
      title="Edit server"
      aria-label="Edit server"
      onclick={() => (launcher.dialog = { mode: "edit", id: server.id })}
    >
      <Icon name="pencil" size={16} />
    </button>
  </div>

  {#key server.id}
    <div class="headline">
      <span class="eyebrow">{online ? "World" : "Server"}</span>
      <h1 class="title {titleSize}" class:dim={!online}>{title}</h1>
      <p class="sub">
        <span>{server.name}</span>
        <span class="sep">/</span>
        <span class="mono">{server.address}</span>
      </p>
    </div>

    {#if online}
      <div class="cards">
        <article class="card">
          <span class="label"><Icon name="users" size={14} />Players</span>
          <strong class="value mono">{online.players}<small>/{online.maxPlayers}</small></strong>
          <span class="slots" aria-hidden="true">
            {#each Array.from({ length: online.maxPlayers }, (_, i) => i) as slot (slot)}
              <span class:on={slot < online.players}></span>
            {/each}
          </span>
        </article>
        <article class="card">
          <span class="label"><Icon name="crown" size={14} />Host</span>
          <strong class="value">{online.hostName || "Open seat"}</strong>
          <span class="note">{online.hostName ? "Runs the missions" : "First to join hosts"}</span>
        </article>
        <article class="card">
          <span class="label"><Icon name="disk" size={14} />Story</span>
          {#if online.world === "ready"}
            <strong class="value mono">rev {online.revision}</strong>
            <span class="note">{online.autosave ? "Autosave on" : "Save points only"}</span>
          {:else if online.world === "empty"}
            <strong class="value">New world</strong>
            <span class="note">The first host save starts it</span>
          {:else}
            <strong class="value">No world</strong>
            <span class="note">This server keeps no save</span>
          {/if}
        </article>
        <article class="card">
          <span class="label"><Icon name="clock" size={14} />Last save</span>
          <strong class="value">{online.savedAt ? timeAgo(online.savedAt) : "Never"}</strong>
          <span class="note">{online.savedBy ? `by ${online.savedBy}` : "Nothing saved yet"}</span>
        </article>
      </div>
    {:else if status && !probing}
      <div class="trouble">
        <Icon name="alert" size={18} />
        <div>
          <strong>No answer from {server.address}</strong>
          <p>Check that the server is running and its UDP port is open, then try again.</p>
        </div>
        <button class="btn" onclick={() => launcher.refresh(server.id)}>Retry</button>
      </div>
    {:else}
      <div class="cards">
        {#each [0, 1, 2, 3] as card (card)}
          <article class="card">
            <span class="skeleton" style="width: 56px; height: 10px"></span>
            <span class="skeleton" style="width: 90px; height: 24px"></span>
            <span class="skeleton" style="width: 120px; height: 10px"></span>
          </article>
        {/each}
      </div>
    {/if}
  {/key}
</div>

<style>
  .hero {
    display: grid;
    gap: 26px;
    align-content: start;
  }

  .status {
    display: flex;
    align-items: center;
    gap: 12px;
  }

  .status .btn {
    width: 34px;
    height: 34px;
    color: var(--muted);
  }

  .status .fav {
    color: var(--amber);
  }

  .spacer {
    flex: 1;
  }

  .facts {
    display: inline-flex;
    gap: 8px;
    font-size: 12px;
    color: var(--muted);
  }

  .sep {
    color: var(--faint);
  }

  .good {
    color: var(--good);
  }

  .fair {
    color: var(--warn);
  }

  .poor {
    color: var(--bad);
  }

  .pulse {
    animation: pulse 1.2s ease-in-out infinite;
  }

  @keyframes pulse {
    50% {
      opacity: 0.3;
    }
  }

  .spin :global(svg) {
    animation: turn 0.9s linear infinite;
  }

  @keyframes turn {
    to {
      transform: rotate(360deg);
    }
  }

  .headline {
    display: grid;
    gap: 6px;
    animation: rise 420ms var(--ease) both;
  }

  .title {
    margin: 0;
    font-family: var(--font-display);
    font-weight: 400;
    line-height: 0.92;
    letter-spacing: 0.01em;
    text-transform: uppercase;
    overflow-wrap: anywhere;
    background: linear-gradient(180deg, #fff8f1 0%, #ffe1cc 45%, #ff9a63 100%);
    -webkit-background-clip: text;
    background-clip: text;
    color: transparent;
    filter: drop-shadow(0 6px 30px rgba(255, 106, 61, 0.25));
  }

  .title.l {
    font-size: 104px;
  }

  .title.m {
    font-size: 80px;
  }

  .title.s {
    font-size: 56px;
  }

  .title.dim {
    background: linear-gradient(180deg, #d9d2e0, #6d6578);
    -webkit-background-clip: text;
    background-clip: text;
    filter: none;
  }

  .sub {
    display: flex;
    gap: 8px;
    margin: 4px 0 0;
    color: var(--muted);
    font-size: 13px;
  }

  .cards {
    display: grid;
    grid-template-columns: repeat(4, minmax(0, 1fr));
    gap: 12px;
    max-width: 760px;
    animation: rise 520ms 60ms var(--ease) both;
  }

  .card {
    display: grid;
    gap: 6px;
    align-content: start;
    min-height: 108px;
    padding: 14px 16px;
    border-radius: var(--radius);
    background: rgba(17, 14, 24, 0.6);
    border: 1px solid var(--line);
    backdrop-filter: blur(14px);
  }

  :global(.calm) .card {
    backdrop-filter: none;
    background: rgba(17, 14, 24, 0.92);
  }

  .label {
    display: inline-flex;
    align-items: center;
    gap: 7px;
    font-size: 11px;
    font-weight: 650;
    letter-spacing: 0.12em;
    text-transform: uppercase;
    color: var(--faint);
  }

  .value {
    font-size: 21px;
    font-weight: 680;
    letter-spacing: -0.01em;
    white-space: nowrap;
    overflow: hidden;
    text-overflow: ellipsis;
  }

  .value small {
    font-size: 14px;
    color: var(--faint);
    font-weight: 500;
  }

  .note {
    font-size: 12px;
    color: var(--muted);
  }

  .slots {
    display: flex;
    gap: 4px;
    margin-top: 2px;
  }

  .slots span {
    flex: 1;
    height: 4px;
    border-radius: 2px;
    background: var(--surface-strong);
  }

  .slots span.on {
    background: var(--sunset);
    background-size: 800% 100%;
    box-shadow: 0 0 8px rgba(255, 106, 61, 0.45);
  }

  .trouble {
    display: flex;
    align-items: center;
    gap: 14px;
    max-width: 760px;
    padding: 16px 18px;
    border-radius: var(--radius);
    color: var(--bad);
    background: rgba(255, 93, 108, 0.06);
    border: 1px solid rgba(255, 93, 108, 0.2);
    animation: rise 420ms var(--ease) both;
  }

  .trouble div {
    flex: 1;
    color: var(--text);
  }

  .trouble p {
    margin: 2px 0 0;
    font-size: 12.5px;
    color: var(--muted);
  }
</style>

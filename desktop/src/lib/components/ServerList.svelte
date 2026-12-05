<script lang="ts">
  import { launcher } from "../launcher.svelte";
  import { pingTone } from "../format";
  import Icon from "./Icon.svelte";

  const anyProbing = $derived(Object.values(launcher.probing).some(Boolean));
</script>

<aside class="rail">
  <div class="head">
    <span class="eyebrow">Servers</span>
    <div class="tools">
      <button
        class="btn ghost icon small"
        class:spin={anyProbing}
        title="Refresh all"
        aria-label="Refresh all servers"
        disabled={launcher.servers.length === 0}
        onclick={() => launcher.refreshAll()}
      >
        <Icon name="refresh" size={15} />
      </button>
      <button
        class="btn ghost icon small"
        title="Add server"
        aria-label="Add server"
        onclick={() => (launcher.dialog = { mode: "add" })}
      >
        <Icon name="plus" size={16} />
      </button>
    </div>
  </div>

  {#if launcher.servers.length === 0}
    <div class="empty">
      <div class="empty-mark"><Icon name="globe" size={22} /></div>
      <p>No servers yet.</p>
      <p class="hint">Ask whoever hosts your world for the address.</p>
      <button class="btn" onclick={() => (launcher.dialog = { mode: "add" })}>
        <Icon name="plus" size={15} /> Add server
      </button>
    </div>
  {:else}
    <ul class="list">
      {#each launcher.servers as server, index (server.id)}
        {@const status = launcher.statuses[server.id]}
        {@const probing = launcher.probing[server.id] && !status}
        <li style:animation-delay="{index * 40}ms">
          <button
            class="row"
            class:selected={launcher.settings.selectedServer === server.id}
            onclick={() => launcher.select(server.id)}
            ondblclick={() => launcher.play()}
          >
            <span class="line1">
              <span class="name">{server.name}</span>
              {#if server.favorite}
                <span class="fav"><Icon name="star" size={12} filled /></span>
              {/if}
            </span>
            <span class="line2">
              <span class="addr mono">{server.address}</span>
              {#if probing}
                <span class="skeleton pill"></span>
              {:else if status?.online}
                <span class="meta">
                  <span class="players mono">{status.players}/{status.maxPlayers}</span>
                  <span class="ping {status.compatible ? pingTone(status.ping) : 'poor'}">
                    <span class="dot"></span>
                    <span class="mono">{status.compatible ? `${status.ping}ms` : "version"}</span>
                  </span>
                </span>
              {:else if status}
                <span class="ping off"><span class="dot"></span><span class="mono">offline</span></span>
              {/if}
            </span>
          </button>
        </li>
      {/each}
    </ul>
  {/if}

  <footer class="foot">
    <button class="check" onclick={() => (launcher.settingsOpen = true)}>
      <span class="state" class:ok={launcher.gameReady}>
        <Icon name={launcher.gameReady ? "check" : "alert"} size={13} />
      </span>
      <span>
        {launcher.gameVerified ? "GTA SA 1.0 US ready" : launcher.gameReady ? "Game found, build not verified" : "Game folder needs attention"}
      </span>
    </button>
    <button class="check" onclick={() => (launcher.settingsOpen = true)}>
      <span class="state" class:ok={launcher.keyReady}>
        <Icon name={launcher.keyReady ? "check" : "alert"} size={13} />
      </span>
      <span>{launcher.keyReady ? "Beta key verified" : "Beta key missing"}</span>
    </button>
  </footer>
</aside>

<style>
  .rail {
    position: relative;
    z-index: 2;
    display: flex;
    flex-direction: column;
    width: 300px;
    flex: none;
    border-right: 1px solid var(--line);
    background: linear-gradient(180deg, rgba(17, 15, 23, 0.92), rgba(12, 10, 17, 0.96));
  }

  .head {
    display: flex;
    align-items: center;
    justify-content: space-between;
    padding: 16px 12px 10px 20px;
  }

  .tools {
    display: flex;
    gap: 2px;
  }

  .small {
    width: 30px;
    height: 30px;
    color: var(--muted);
  }

  .spin :global(svg) {
    animation: turn 0.9s linear infinite;
  }

  @keyframes turn {
    to {
      transform: rotate(360deg);
    }
  }

  .list {
    list-style: none;
    margin: 0;
    padding: 0 10px;
    display: grid;
    gap: 4px;
    align-content: start;
    overflow-y: auto;
    flex: 1;
    scrollbar-width: thin;
    scrollbar-color: var(--line-strong) transparent;
  }

  .list li {
    animation: rise 380ms var(--ease) both;
  }

  .row {
    position: relative;
    display: grid;
    gap: 4px;
    width: 100%;
    padding: 11px 12px 11px 14px;
    border-radius: var(--radius);
    text-align: left;
    border: 1px solid transparent;
    transition:
      background 160ms var(--ease),
      border-color 160ms var(--ease);
  }

  .row:hover {
    background: var(--surface);
  }

  .row.selected {
    background: var(--sunset-soft);
    border-color: rgba(255, 138, 61, 0.22);
  }

  .row.selected::before {
    content: "";
    position: absolute;
    left: -1px;
    top: 12px;
    bottom: 12px;
    width: 3px;
    border-radius: 3px;
    background: var(--sunset);
    box-shadow: 0 0 12px rgba(255, 106, 61, 0.6);
  }

  .line1,
  .line2 {
    display: flex;
    align-items: center;
    justify-content: space-between;
    gap: 8px;
    min-width: 0;
  }

  .name {
    font-weight: 620;
    white-space: nowrap;
    overflow: hidden;
    text-overflow: ellipsis;
  }

  .fav {
    color: var(--amber);
    display: grid;
  }

  .addr {
    font-size: 11.5px;
    color: var(--faint);
    white-space: nowrap;
    overflow: hidden;
    text-overflow: ellipsis;
  }

  .meta {
    display: flex;
    align-items: center;
    gap: 10px;
    flex: none;
    font-size: 11.5px;
  }

  .players {
    color: var(--muted);
  }

  .ping {
    display: inline-flex;
    align-items: center;
    gap: 6px;
    font-size: 11.5px;
    flex: none;
  }

  .ping .dot {
    width: 6px;
    height: 6px;
  }

  .good {
    color: var(--good);
  }

  .fair {
    color: var(--warn);
  }

  .poor,
  .off {
    color: var(--bad);
  }

  .off {
    opacity: 0.8;
  }

  .pill {
    width: 64px;
    height: 12px;
  }

  .empty {
    flex: 1;
    display: grid;
    place-content: center;
    justify-items: center;
    gap: 6px;
    padding: 24px;
    text-align: center;
  }

  .empty p {
    margin: 0;
  }

  .empty .btn {
    margin-top: 12px;
  }

  .empty-mark {
    display: grid;
    place-items: center;
    width: 48px;
    height: 48px;
    margin-bottom: 8px;
    border-radius: 14px;
    color: var(--orange);
    background: var(--sunset-soft);
    border: 1px solid rgba(255, 138, 61, 0.2);
  }

  .foot {
    display: grid;
    gap: 2px;
    padding: 10px;
    border-top: 1px solid var(--line);
  }

  .check {
    display: flex;
    align-items: center;
    gap: 10px;
    padding: 7px 10px;
    border-radius: var(--radius-s);
    font-size: 12.5px;
    color: var(--muted);
    text-align: left;
  }

  .check:hover {
    background: var(--surface);
    color: var(--text);
  }

  .state {
    display: grid;
    place-items: center;
    width: 20px;
    height: 20px;
    border-radius: 6px;
    color: var(--warn);
    background: rgba(255, 200, 87, 0.1);
  }

  .state.ok {
    color: var(--good);
    background: rgba(95, 227, 161, 0.1);
  }
</style>

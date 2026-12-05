<script lang="ts">
  import { launcher } from "../launcher.svelte";
  import { pingTone } from "../format";
  import Icon from "./Icon.svelte";

  const anyProbing = $derived(Object.values(launcher.probing).some(Boolean));
</script>

<aside class="rail panel deep">
  <header class="head">
    <h2 class="gothic">Servers</h2>
    <div class="tools">
      <button
        class="btn bare icon"
        class:spin={anyProbing}
        title="Refresh all"
        aria-label="Refresh all servers"
        disabled={launcher.servers.length === 0}
        onclick={() => launcher.refreshAll()}
      >
        <Icon name="refresh" size={16} />
      </button>
      <button
        class="btn icon"
        title="Add server"
        aria-label="Add server"
        onclick={() => (launcher.dialog = { mode: "add" })}
      >
        <Icon name="plus" size={17} />
      </button>
    </div>
  </header>

  {#if launcher.servers.length === 0}
    <div class="empty">
      <p class="gothic">No crew yet</p>
      <p class="hint">Ask whoever hosts your world for the address.</p>
      <button class="btn solid" onclick={() => (launcher.dialog = { mode: "add" })}>Add server</button>
    </div>
  {:else}
    <ul class="list">
      {#each launcher.servers as server, index (server.id)}
        {@const status = launcher.statuses[server.id]}
        {@const probing = launcher.probing[server.id] && !status}
        <li style:animation-delay="{index * 35}ms">
          <button
            class="row"
            class:selected={launcher.settings.selectedServer === server.id}
            onclick={() => launcher.select(server.id)}
            ondblclick={() => launcher.play()}
          >
            <span class="name">
              <span class="text">{server.name}</span>
              {#if server.favorite}
                <Icon name="star" size={12} filled />
              {/if}
              {#if status?.online && status.password}
                <span class="lock" title={server.password ? "Password saved" : "Needs a password"}>
                  <Icon name="lock" size={12} />
                </span>
              {/if}
            </span>
            <span class="meta cond">
              <span class="addr">{server.address}</span>
              {#if probing}
                <span class="dot idle"></span>
              {:else if status?.online}
                <span class="state">
                  {status.players}/{status.maxPlayers}
                  <span class="dot {status.compatible ? pingTone(status.ping) : 'bad'}"></span>
                </span>
              {:else if status}
                <span class="state">off <span class="dot bad"></span></span>
              {/if}
            </span>
          </button>
        </li>
      {/each}
    </ul>
  {/if}

  <footer class="foot">
    <button class="check" onclick={() => (launcher.settingsOpen = true)}>
      <span class="box" class:ok={launcher.gameReady}>
        <Icon name={launcher.gameReady ? "check" : "alert"} size={12} />
      </span>
      {launcher.gameVerified
        ? "GTA SA 1.0 US ready"
        : launcher.gameReady
          ? "Game found, build not verified"
          : "Game folder needs attention"}
    </button>
    <button class="check" onclick={() => (launcher.settingsOpen = true)}>
      <span class="box" class:ok={launcher.keyReady}>
        <Icon name={launcher.keyReady ? "check" : "alert"} size={12} />
      </span>
      {launcher.keyReady ? "Beta key verified" : "Beta key missing"}
    </button>
  </footer>
</aside>

<style>
  .rail {
    grid-area: rail;
    display: flex;
    flex-direction: column;
  }

  .head {
    display: flex;
    align-items: center;
    justify-content: space-between;
    padding: 16px 14px 12px 18px;
  }

  .head h2 {
    font-size: 34px;
  }

  .tools {
    display: flex;
    gap: 6px;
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
    flex: 1;
    min-height: 0;
    margin: 0;
    padding: 0;
    list-style: none;
    overflow-y: auto;
    scrollbar-width: thin;
  }

  .list li {
    animation: enter 260ms var(--ease) both;
  }

  .row {
    display: grid;
    gap: 2px;
    width: 100%;
    padding: 10px 16px 10px 14px;
    border-left: 4px solid transparent;
    text-align: left;
    transition:
      background 120ms var(--ease),
      color 120ms var(--ease);
  }

  .row:hover {
    background: color-mix(in srgb, var(--fg) 9%, transparent);
  }

  .row.selected {
    background: var(--accent);
    color: var(--accent-ink);
    border-left-color: var(--accent-ink);
  }

  .name {
    display: flex;
    align-items: center;
    gap: 6px;
    font-size: 16px;
    font-weight: 600;
  }

  .text {
    overflow: hidden;
    text-overflow: ellipsis;
    white-space: nowrap;
  }

  .meta {
    display: flex;
    align-items: center;
    justify-content: space-between;
    gap: 10px;
    font-size: 14px;
    opacity: 0.78;
  }

  .addr {
    overflow: hidden;
    text-overflow: ellipsis;
    white-space: nowrap;
  }

  .state {
    display: inline-flex;
    align-items: center;
    gap: 7px;
  }

  .empty {
    flex: 1;
    display: grid;
    align-content: center;
    justify-items: start;
    gap: 10px;
    padding: 0 18px 40px;
  }

  .empty .gothic {
    font-size: 30px;
  }

  .foot {
    display: grid;
    gap: 2px;
    padding: 10px 10px 12px;
    border-top: 2px solid color-mix(in srgb, var(--fg) 18%, transparent);
  }

  .check {
    display: flex;
    align-items: center;
    gap: 10px;
    padding: 6px 8px;
    font-size: 13.5px;
    text-align: left;
  }

  .check:hover {
    background: color-mix(in srgb, var(--fg) 9%, transparent);
  }

  .box {
    display: grid;
    place-items: center;
    width: 18px;
    height: 18px;
    background: var(--bad);
    color: var(--paper);
  }

  .box.ok {
    background: var(--good);
  }
</style>

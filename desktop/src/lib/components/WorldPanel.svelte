<script lang="ts">
  import { launcher } from "../launcher.svelte";
  import { pingTone } from "../format";
  import Icon from "./Icon.svelte";

  const server = $derived(launcher.selected);
  const status = $derived(launcher.selectedStatus);
  const online = $derived(status?.online ? status : null);
  const probing = $derived(server ? launcher.probing[server.id] === true : false);
  const title = $derived(online?.worldName || server?.name || "No server picked");
  const size = $derived(title.length > 22 ? "s" : title.length > 14 ? "m" : "l");
</script>

<section class="world panel tone">
  {#if server}
    <div class="top">
      {#if !status}
        <span class="chip"><span class="dot idle"></span>Checking</span>
      {:else if online && online.compatible}
        <span class="chip"><span class="dot {pingTone(online.ping)}"></span>Online</span>
        <span class="facts cond">{online.ping} ms / v{online.version}</span>
      {:else if online}
        <span class="chip"><span class="dot bad"></span>Version mismatch</span>
        <span class="facts cond">server v{online.version} / you v{launcher.info.version}</span>
      {:else}
        <span class="chip"><span class="dot bad"></span>No answer</span>
      {/if}
      <span class="spacer"></span>
      <button
        class="btn bare icon"
        class:spin={probing}
        title="Refresh"
        aria-label="Refresh server"
        onclick={() => launcher.refresh(server.id)}
      >
        <Icon name="refresh" size={16} />
      </button>
      <button
        class="btn bare icon"
        title={server.favorite ? "Unpin" : "Pin to top"}
        aria-label="Toggle favorite"
        onclick={() => launcher.toggleFavorite(server.id)}
      >
        <Icon name="star" size={16} filled={server.favorite} />
      </button>
      <button
        class="btn bare icon"
        title="Edit server"
        aria-label="Edit server"
        onclick={() => (launcher.dialog = { mode: "edit", id: server.id })}
      >
        <Icon name="pencil" size={16} />
      </button>
    </div>

    {#key server.id}
      <h1 class="title gothic {size}">{title}</h1>
    {/key}
    {#if status && !online && !probing}
      <p class="sub">Nothing answered at {server.address}. Check that the server runs and UDP is open.</p>
    {:else}
      <p class="sub cond">{online?.worldName ? `${server.name} / ` : ""}{server.address}</p>
    {/if}
  {:else}
    <span class="label">World</span>
    <h1 class="title gothic m">{title}</h1>
    <p class="sub">Add the server your crew plays on to see its world here.</p>
  {/if}
</section>

<style>
  .world {
    display: flex;
    flex-direction: column;
    justify-content: space-between;
    padding: 14px 16px 16px 20px;
  }

  .top {
    display: flex;
    align-items: center;
    gap: 10px;
  }

  .spacer {
    flex: 1;
  }

  .facts {
    font-size: 14px;
    opacity: 0.8;
  }

  .spin :global(svg) {
    animation: turn 0.9s linear infinite;
  }

  @keyframes turn {
    to {
      transform: rotate(360deg);
    }
  }

  .title {
    overflow: hidden;
    text-overflow: ellipsis;
    white-space: nowrap;
    padding: 4px 0 2px;
    animation: enter 320ms var(--ease) both;
  }

  .title.l {
    font-size: 68px;
  }

  .title.m {
    font-size: 54px;
  }

  .title.s {
    font-size: 40px;
  }

  .sub {
    font-size: 14.5px;
    opacity: 0.8;
    overflow: hidden;
    text-overflow: ellipsis;
    white-space: nowrap;
  }
</style>

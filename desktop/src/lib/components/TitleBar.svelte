<script lang="ts">
  import { launcher } from "../launcher.svelte";
  import Icon from "./Icon.svelte";
</script>

<header class="titlebar" data-tauri-drag-region>
  <div class="brand" data-tauri-drag-region>
    <span class="word gothic" data-tauri-drag-region>AndreasWorlds</span>
    {#if launcher.info.version}
      <span class="version cond" data-tauri-drag-region>v{launcher.info.version}</span>
    {/if}
  </div>
  <div class="actions">
    <button
      class="ctl"
      class:active={launcher.settingsOpen}
      title="Settings"
      aria-label="Settings"
      onclick={() => (launcher.settingsOpen = !launcher.settingsOpen)}
    >
      <Icon name="gear" size={17} />
      {#if launcher.booted && !launcher.setupDone}
        <span class="badge" aria-hidden="true"></span>
      {/if}
    </button>
    <button class="ctl" title="Minimize" aria-label="Minimize" onclick={() => launcher.minimize()}>
      <Icon name="minus" size={17} />
    </button>
    <button class="ctl close" title="Close" aria-label="Close" onclick={() => launcher.quit()}>
      <Icon name="close" size={17} />
    </button>
  </div>
</header>

<style>
  .titlebar {
    display: flex;
    align-items: center;
    justify-content: space-between;
    height: 40px;
    flex: none;
    padding-left: 12px;
    background: var(--paper);
    color: var(--ink);
  }

  .brand {
    display: flex;
    align-items: baseline;
    gap: 10px;
  }

  .word {
    font-size: 27px;
    line-height: 1;
  }

  .version {
    font-size: 12.5px;
    opacity: 0.55;
  }

  .actions {
    display: flex;
    height: 100%;
  }

  .ctl {
    position: relative;
    display: grid;
    place-items: center;
    width: 46px;
    height: 100%;
    transition: background 120ms var(--ease);
  }

  .ctl:hover,
  .ctl.active {
    background: var(--paper-dim);
  }

  .ctl.close:hover {
    background: var(--bad);
    color: var(--paper);
  }

  .badge {
    position: absolute;
    top: 9px;
    right: 11px;
    width: 7px;
    height: 7px;
    background: var(--bad);
  }
</style>

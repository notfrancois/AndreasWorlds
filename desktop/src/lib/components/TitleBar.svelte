<script lang="ts">
  import { launcher } from "../launcher.svelte";
  import Icon from "./Icon.svelte";
</script>

<header class="titlebar" data-tauri-drag-region>
  <div class="brand" data-tauri-drag-region>
    <span class="mark" aria-hidden="true"></span>
    <span class="word" data-tauri-drag-region>COOP<span class="slash">/</span>ANDREAS</span>
    {#if launcher.info.version}
      <span class="version mono" data-tauri-drag-region>{launcher.info.version}</span>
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
      <Icon name="gear" />
      {#if launcher.booted && !launcher.setupDone}
        <span class="badge" aria-hidden="true"></span>
      {/if}
    </button>
    <span class="sep" aria-hidden="true"></span>
    <button class="ctl" title="Minimize" aria-label="Minimize" onclick={() => launcher.minimize()}>
      <Icon name="minus" />
    </button>
    <button class="ctl close" title="Close" aria-label="Close" onclick={() => launcher.quit()}>
      <Icon name="close" />
    </button>
  </div>
</header>

<style>
  .titlebar {
    position: relative;
    z-index: 20;
    display: flex;
    align-items: center;
    justify-content: space-between;
    height: 44px;
    padding: 0 6px 0 16px;
    border-bottom: 1px solid var(--line);
    background: rgba(9, 8, 13, 0.6);
  }

  .brand {
    display: flex;
    align-items: center;
    gap: 10px;
  }

  .mark {
    width: 18px;
    height: 18px;
    border-radius: 5px;
    background: var(--sunset);
    mask-image: linear-gradient(180deg, #000 0 48%, transparent 48% 58%, #000 58% 72%, transparent 72% 80%, #000 80%);
  }

  .word {
    font-family: var(--font-display);
    font-size: 17px;
    letter-spacing: 0.06em;
  }

  .slash {
    color: var(--orange);
    margin: 0 1px;
  }

  .version {
    font-size: 11px;
    color: var(--faint);
    padding: 2px 6px;
    border: 1px solid var(--line);
    border-radius: 6px;
  }

  .actions {
    display: flex;
    align-items: center;
    gap: 2px;
  }

  .ctl {
    position: relative;
    display: grid;
    place-items: center;
    width: 38px;
    height: 32px;
    border-radius: 8px;
    color: var(--muted);
    transition:
      background 140ms var(--ease),
      color 140ms var(--ease);
  }

  .ctl:hover,
  .ctl.active {
    background: var(--surface-strong);
    color: var(--text);
  }

  .ctl.close:hover {
    background: #e5484d;
    color: #fff;
  }

  .badge {
    position: absolute;
    top: 6px;
    right: 8px;
    width: 7px;
    height: 7px;
    border-radius: 50%;
    background: var(--orange);
    box-shadow: 0 0 0 2px var(--bg);
  }

  .sep {
    width: 1px;
    height: 18px;
    margin: 0 6px;
    background: var(--line-strong);
  }
</style>

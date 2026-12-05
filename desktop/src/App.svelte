<script lang="ts">
  import { onMount } from "svelte";
  import { launcher } from "./lib/launcher.svelte";
  import Backdrop from "./lib/components/Backdrop.svelte";
  import PlayBar from "./lib/components/PlayBar.svelte";
  import ServerDialog from "./lib/components/ServerDialog.svelte";
  import ServerHero from "./lib/components/ServerHero.svelte";
  import ServerList from "./lib/components/ServerList.svelte";
  import SettingsPanel from "./lib/components/SettingsPanel.svelte";
  import TitleBar from "./lib/components/TitleBar.svelte";
  import Welcome from "./lib/components/Welcome.svelte";

  onMount(() => {
    void launcher.init();
    return () => launcher.dispose();
  });
</script>

<div class="shell" class:calm={launcher.settings.reducedEffects}>
  <TitleBar />
  {#if launcher.fatal}
    <div class="fatal">
      <strong>The launcher could not start</strong>
      <p class="mono">{launcher.fatal}</p>
    </div>
  {:else if launcher.booted}
    <main class="body">
      <ServerList />
      <section class="stage">
        <Backdrop still={launcher.launching || launcher.settingsOpen || launcher.dialog !== null} />
        <div class="content">
          {#if launcher.selected}
            <ServerHero server={launcher.selected} status={launcher.selectedStatus} />
          {:else}
            <Welcome />
          {/if}
          <PlayBar />
        </div>
      </section>
    </main>
    {#if launcher.settingsOpen}
      <SettingsPanel />
    {/if}
    {#if launcher.dialog}
      <ServerDialog />
    {/if}
  {:else}
    <div class="boot" aria-label="Loading">
      <span class="sun"></span>
    </div>
  {/if}
</div>

<style>
  .shell {
    display: flex;
    flex-direction: column;
    height: 100%;
    background: var(--bg);
  }

  .body {
    display: flex;
    flex: 1;
    min-height: 0;
  }

  .stage {
    position: relative;
    flex: 1;
    min-width: 0;
    overflow: hidden;
  }

  .content {
    position: relative;
    z-index: 1;
    display: flex;
    flex-direction: column;
    justify-content: space-between;
    gap: 24px;
    height: 100%;
    padding: 28px 36px 32px;
  }

  .boot,
  .fatal {
    flex: 1;
    display: grid;
    place-content: center;
    justify-items: center;
    gap: 8px;
    text-align: center;
  }

  .fatal p {
    max-width: 520px;
    color: var(--bad);
    font-size: 12.5px;
  }

  .sun {
    width: 56px;
    height: 56px;
    border-radius: 50%;
    background: var(--sunset);
    mask-image: linear-gradient(180deg, #000 0 50%, transparent 50% 58%, #000 58% 70%, transparent 70% 79%, #000 79%);
    animation: breathe 1.6s ease-in-out infinite;
  }

  @keyframes breathe {
    50% {
      transform: scale(0.9);
      opacity: 0.6;
    }
  }
</style>

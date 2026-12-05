<script lang="ts">
  import { launcher } from "../launcher.svelte";
  import { isValidAddress } from "../format";
  import Icon from "./Icon.svelte";

  const target = launcher.dialog;
  const editing = target?.mode === "edit" ? launcher.settings.servers.find((s) => s.id === target.id) : undefined;

  let name = $state(editing?.name ?? "");
  let address = $state(editing?.address ?? "");
  let touched = $state(false);
  let confirmRemove = $state(false);
  let nameInput: HTMLInputElement | undefined = $state();

  $effect(() => {
    nameInput?.focus();
  });

  const addressOk = $derived(isValidAddress(address));
  const canSave = $derived(name.trim().length > 0 && addressOk);

  function submit(event: SubmitEvent) {
    event.preventDefault();
    touched = true;
    if (canSave) {
      void launcher.upsertServer({ id: editing?.id, name, address });
    }
  }

  function close() {
    launcher.dialog = null;
  }
</script>

<svelte:window onkeydown={(event) => event.key === "Escape" && close()} />

<div class="scrim" role="presentation" onclick={(event) => event.target === event.currentTarget && close()}>
  <form class="dialog" onsubmit={submit} aria-labelledby="dialog-title">
    <header>
      <div>
        <span class="eyebrow">{editing ? "Edit server" : "New server"}</span>
        <h2 id="dialog-title">{editing ? editing.name : "Where does your crew play?"}</h2>
      </div>
      <button type="button" class="btn ghost icon" aria-label="Close" onclick={close}>
        <Icon name="close" />
      </button>
    </header>

    <label class="field">
      <span>Name</span>
      <input class="input" bind:this={nameInput} bind:value={name} maxlength="40" placeholder="Grove Street crew" />
    </label>

    <label class="field">
      <span>Address</span>
      <input
        class="input mono"
        class:invalid={touched && !addressOk}
        bind:value={address}
        maxlength="80"
        spellcheck="false"
        placeholder="192.168.1.20:6767"
        onblur={() => (touched = true)}
      />
      <span class="hint" class:bad={touched && !addressOk}>
        {touched && !addressOk ? "Use host:port, for example 192.168.1.20:6767" : "IP or hostname. Port 6767 if you leave it out."}
      </span>
    </label>

    <footer>
      {#if editing}
        {#if confirmRemove}
          <button type="button" class="btn danger" onclick={() => launcher.removeServer(editing.id)}>
            <Icon name="trash" size={15} /> Remove for good
          </button>
        {:else}
          <button type="button" class="btn ghost danger" onclick={() => (confirmRemove = true)}>
            <Icon name="trash" size={15} /> Remove
          </button>
        {/if}
      {/if}
      <span class="grow"></span>
      <button type="button" class="btn ghost" onclick={close}>Cancel</button>
      <button type="submit" class="btn accent" disabled={!canSave}>{editing ? "Save" : "Add server"}</button>
    </footer>
  </form>
</div>

<style>
  .scrim {
    position: fixed;
    inset: 0;
    z-index: 50;
    display: grid;
    place-items: center;
    background: rgba(5, 4, 8, 0.62);
    backdrop-filter: blur(6px);
    animation: fade 180ms var(--ease) both;
  }

  :global(.calm) .scrim {
    backdrop-filter: none;
    background: rgba(5, 4, 8, 0.82);
  }

  .dialog {
    display: grid;
    gap: 18px;
    width: 440px;
    padding: 22px;
    border-radius: var(--radius-l);
    background: linear-gradient(180deg, #17131f, #110e17);
    border: 1px solid var(--line-strong);
    box-shadow: 0 30px 80px -20px rgba(0, 0, 0, 0.8);
    animation: rise 260ms var(--ease) both;
  }

  header {
    display: flex;
    align-items: flex-start;
    justify-content: space-between;
    gap: 12px;
  }

  h2 {
    margin: 4px 0 0;
    font-size: 19px;
    font-weight: 680;
    letter-spacing: -0.01em;
  }

  footer {
    display: flex;
    align-items: center;
    gap: 8px;
    margin-top: 4px;
  }

  .grow {
    flex: 1;
  }

  @keyframes fade {
    from {
      opacity: 0;
    }
  }
</style>

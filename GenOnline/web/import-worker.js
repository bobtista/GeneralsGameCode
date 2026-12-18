// Copies the files the player picked into the origin private file system. Safari writes such files only from a worker.
const CHUNK = 16 * 1024 * 1024;

async function folderFor(root, parts) {
	let folder = root;
	for (const part of parts) {
		folder = await folder.getDirectoryHandle(part, { create: true });
	}
	return folder;
}

// A new import replaces the old copy, so files the player removed or renamed do not stay behind.
async function clearFolder(folder, keep) {
	const names = [];
	for await (const name of folder.keys()) {
		if (name !== keep) {
			names.push(name);
		}
	}
	for (const name of names) {
		await folder.removeEntry(name, { recursive: true });
	}
}

async function copyFile(folder, name, file) {
	const handle = await (await folder.getFileHandle(name, { create: true })).createSyncAccessHandle();
	try {
		handle.truncate(0);
		for (let at = 0; at < file.size; at += CHUNK) {
			const bytes = new Uint8Array(await file.slice(at, at + CHUNK).arrayBuffer());
			for (let done = 0; done < bytes.length;) {
				const written = handle.write(bytes.subarray(done), { at: at + done });
				if (written <= 0) {
					throw new Error('the browser storage accepted no more bytes of ' + name);
				}
				done += written;
			}
		}
		handle.flush();
	} finally {
		handle.close();
	}
}

onmessage = async (event) => {
	const { target, keep, files } = event.data;
	try {
		const root = await navigator.storage.getDirectory();
		await clearFolder(await folderFor(root, target), keep);
		let done = 0;
		for (const { path, file } of files) {
			const parts = target.concat(path.split('/'));
			const name = parts.pop();
			await copyFile(await folderFor(root, parts), name, file);
			postMessage({ progress: ++done, total: files.length });
		}
		postMessage({ finished: true });
	} catch (error) {
		postMessage({ error: String(error) });
	}
};

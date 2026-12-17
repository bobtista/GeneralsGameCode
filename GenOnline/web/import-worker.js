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

// Chrome reports a backslash in a file name as a slash, so a stray Windows log file such as \Perf.txt arrives with an empty folder name the storage refuses.
function storable(parts) {
	return parts.every((part) => part !== '' && part !== '.' && part !== '..' && !part.includes('\\'));
}

onmessage = async (event) => {
	const { target, keep, files } = event.data;
	try {
		const root = await navigator.storage.getDirectory();
		await clearFolder(await folderFor(root, target), keep);
		let done = 0;
		const skipped = [];
		for (const { path, file } of files) {
			const parts = target.concat(path.split('/'));
			if (storable(parts)) {
				const name = parts.pop();
				await copyFile(await folderFor(root, parts), name, file);
			} else {
				skipped.push(path);
			}
			postMessage({ progress: ++done, total: files.length });
		}
		postMessage({ finished: true, skipped });
	} catch (error) {
		postMessage({ error: String(error) });
	}
};

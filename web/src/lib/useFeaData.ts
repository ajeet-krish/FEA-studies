import { useEffect, useState } from 'react';
import { FeaDataset, BenchmarksData } from './feaTypes';

const datasetCache = new Map<string, FeaDataset>();
let benchmarksCache: BenchmarksData | null = null;

export function useFeaDataset(fileName: string) {
  const [data, setData] = useState<FeaDataset | null>(() => datasetCache.get(fileName) ?? null);
  const [loading, setLoading] = useState<boolean>(() => !datasetCache.has(fileName));
  const [error, setError] = useState<string | null>(null);

  useEffect(() => {
    let cancelled = false;
    const cached = datasetCache.get(fileName);
    if (cached) {
      setData(cached);
      setLoading(false);
      setError(null);
      return;
    }

    setLoading(true);
    setError(null);
    fetch(`./assets/data/${fileName}`)
      .then((res) => {
        if (!res.ok) throw new Error(`HTTP ${res.status} loading ${fileName}`);
        return res.json();
      })
      .then((json: FeaDataset) => {
        if (cancelled) return;
        datasetCache.set(fileName, json);
        setData(json);
        setLoading(false);
      })
      .catch((err: unknown) => {
        if (cancelled) return;
        setError(err instanceof Error ? err.message : 'Failed to load dataset');
        setLoading(false);
      });

    return () => {
      cancelled = true;
    };
  }, [fileName]);

  return { data, loading, error };
}

export function useBenchmarksData() {
  const [data, setData] = useState<BenchmarksData | null>(() => benchmarksCache);
  const [loading, setLoading] = useState<boolean>(() => !benchmarksCache);
  const [error, setError] = useState<string | null>(null);

  useEffect(() => {
    if (benchmarksCache) return;
    let cancelled = false;
    fetch('./assets/data/benchmarks.json')
      .then((res) => {
        if (!res.ok) throw new Error(`HTTP ${res.status} loading benchmarks`);
        return res.json();
      })
      .then((json: BenchmarksData) => {
        if (cancelled) return;
        benchmarksCache = json;
        setData(json);
        setLoading(false);
      })
      .catch((err: unknown) => {
        if (cancelled) return;
        setError(err instanceof Error ? err.message : 'Failed to load benchmarks');
        setLoading(false);
      });

    return () => {
      cancelled = true;
    };
  }, []);

  return { data, loading, error };
}

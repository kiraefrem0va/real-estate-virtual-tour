export async function request(path,data) {
    const options=data===undefined?{}:{method:'POST',body:new URLSearchParams(data)};
    const response=await fetch('/api/'+path,options);
    const result=await response.json();
    if(!response.ok) throw new Error(result.error||'Запрос не выполнен');
    return result;
}

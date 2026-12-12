import {readFile} from "node:fs/promises";
import assert from "node:assert/strict";
import {performance} from "node:perf_hooks";

const {instance}=await WebAssembly.instantiate(await readFile(process.argv[2]),
    {env:{sine:Math.sin,cosine:Math.cos}});
const game=instance.exports;
const dt=1/120;
function stats(values){
    const sorted=values.slice().sort((a,b)=>a-b);
    return {meanMs:values.reduce((sum,value)=>sum+value,0)/values.length,
        p95Ms:sorted[Math.ceil(sorted.length*.95)-1],maxMs:sorted.at(-1)};
}
function measure(name,route,cutting){
    game.reset();game.set_saw_enabled(1);game.press(cutting?1:0);
    assert.equal(game.inhabitants(),55);
    const simulation=[],submission=[];
    let peakInstances=0,peakParticles=0,peakMarks=0,dropped=0;
    for(const [direction,frames] of route){
        game.move(direction);
        for(let i=0;i<frames;++i){
            const start=performance.now();
            game.step(dt);game.step(dt);
            const middle=performance.now(),instances=game.render(),end=performance.now();
            simulation.push(middle-start);submission.push(end-middle);
            peakInstances=Math.max(peakInstances,instances);
            peakParticles=Math.max(peakParticles,game.particle_count());
            peakMarks=Math.max(peakMarks,game.stain_count());
            dropped=Math.max(dropped,game.instance_dropped());
        }
    }
    assert.equal(game.collision_storage_ok(),1);
    const report={name,frames:simulation.length,simulation:stats(simulation),submission:stats(submission),
        combined:stats(simulation.map((value,i)=>value+submission[i])),peakInstances,peakParticles,peakMarks,
        dropped,cutCells:game.cut_count(),defeated:55-game.remaining()};
    if(cutting)assert.ok(report.cutCells>0,"Combat workload must really cut actors");
    console.log("PROFILE_WASM_CPU "+JSON.stringify(report));
}
game.reset();for(let i=0;i<180;++i){game.step(dt);game.render();}
measure("55_patrolling",[[0,240]],false);
// Fixed input route through the house and outdoor crowd, not a synthetic
// particle generator. Exact cut/defeat totals are reported, not assumed.
measure("55_crowd_cutting",[[4,96],[1,36],[4,48],[3,90],[2,174],[1,210],[4,24],[3,210],[0,120]],true);

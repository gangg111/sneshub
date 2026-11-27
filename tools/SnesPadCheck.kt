// Host check of the SNES pad geometry (the REAL ControlPad.kt): every button's centre
// presses that button, everything is on screen; prints the layout for a preview.
//   kotlinc -nowarn -cp ~/android-sdk/platforms/android-34/android.jar ../app/src/main/java/com/dklab/nes/ControlPad.kt SnesPadCheck.kt -d padout
//   java -cp padout:$PREFIX/opt/kotlin/lib/kotlin-stdlib.jar SnesPadCheckKt
import com.dklab.nes.*
fun main() {
    for ((w, h, d) in listOf(Triple(2520, 1080, 2.625f), Triple(2184, 1968, 2.625f), Triple(1080, 2520, 2.625f))) {
        val l = PadGeometry.layout(w, h, d)
        val pts = listOf("A" to Triple(l.aCx, l.aCy, GbButtons.A), "B" to Triple(l.bCx, l.bCy, GbButtons.B),
            "X" to Triple(l.xCx, l.xCy, GbButtons.X), "Y" to Triple(l.yCx, l.yCy, GbButtons.Y),
            "L" to Triple(l.lCx, l.lCy, GbButtons.L), "R" to Triple(l.rCx, l.rCy, GbButtons.R),
            "SEL" to Triple(l.selectCx, l.pillCy, GbButtons.SELECT), "START" to Triple(l.startCx, l.pillCy, GbButtons.START),
            "MENU" to Triple(l.menuCx, l.topPillCy, GbButtons.MENU), "UP" to Triple(l.dpadCx, l.dpadCy - l.dpadRadius * 0.7f, GbButtons.UP))
        val bad = pts.filter { (_, p) -> PadGeometry.maskAt(l, p.first, p.second) != p.third }.map { it.first }
        val off = pts.filter { (_, p) -> p.first < 0 || p.first > w || p.second < 0 || p.second > h }.map { it.first }
        println("${w}x$h: wrong=$bad offscreen=$off")
        println("LAYOUT $w $h " + listOf(l.dpadCx, l.dpadCy, l.dpadRadius, l.aCx, l.aCy, l.bCx, l.bCy, l.xCx, l.xCy, l.yCx, l.yCy, l.faceRadius, l.faceHitRadius,
            l.lCx, l.lCy, l.rCx, l.rCy, l.shHalfW, l.shHalfH, l.selectCx, l.startCx, l.pillCy, l.pillHalfW, l.pillHalfH, l.menuCx, l.ffCx, l.rewCx, l.topPillCy, l.topHalfW, l.topHalfH).joinToString(" ") { "%.0f".format(it) })
    }
}

package com.lightwind1.nativethreadsapp

import android.os.Bundle
import android.util.Log
import android.view.View
import android.widget.Button
import androidx.appcompat.app.AppCompatActivity
import com.lightwind1.nativethreadsapp.databinding.ActivityMainBinding


class MainActivity : AppCompatActivity() {

    private lateinit var binding: ActivityMainBinding

    // native methods
    private external fun startNativeThreads()
    private external fun stopNativeThreads()

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        binding = ActivityMainBinding.inflate(layoutInflater)
        setContentView(binding.root)

        // Example of a call to a native method
        binding.sampleText.text = stringFromJNI()

        val startBtn = findViewById<Button>(R.id.button_start)
        val stopBtn = findViewById<Button>(R.id.button_stop)

        startBtn.setOnClickListener { v: View? ->
            startNativeThreads()
            Log.i("MainActivity", "Start requested")
        }

        stopBtn.setOnClickListener { v: View? ->
            stopNativeThreads()
            Log.i("MainActivity", "Stop requested")
        }

        // 简单 UI：两个按钮（start/stop）可选，这里只用日志启动/停止
        // 简单 UI：两个按钮（start/stop）可选，这里只用日志启动/停止
//        setContentView(R.layout.simple_list_item_1)

        // 启动 native 线程

        // 启动 native 线程
//        startNativeThreads()

        // 自动在 10 秒后停止（只是示例，实际可以用按钮）

        // 自动在 10 秒后停止（只是示例，实际可以用按钮）
//        findViewById<View>(R.id.text1).setOnClickListener {
//            stopNativeThreads()
//            Log.i("MainActivity", "Requested native stop")
//        }
    }

    /**
     * A native method that is implemented by the 'nativethreadsapp' native library,
     * which is packaged with this application.
     */
    external fun stringFromJNI(): String

    companion object {
        // Used to load the 'nativethreadsapp' library on application startup.
        init {
            System.loadLibrary("nativethreadsapp")
        }
    }
}